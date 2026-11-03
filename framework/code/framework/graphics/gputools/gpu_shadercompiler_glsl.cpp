// ----------------------------------------------------------------
// File: gpu_shadercompiler_glsl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <glslang/Include/Types.h>
#include <glslang/Public/ShaderLang.h>
#include <glslang/Public/ResourceLimits.h>
#include <SPIRV/GlslangToSpv.h>

#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/gpu/gpu_types.h>
#include "gpu_shadercompiler.h"

#define GLSL_VERSION 450

#define F_TO_STRING2(x) #x
#define F_TO_STRING(x) F_TO_STRING2(x)

static constexpr const char* SHADER_STAGE_HEADERS[F_GPU_MAX_SHADER_STAGES] = {
	"#define STAGE_VERTEX\n"
	"#define F_OPENGL_STORAGE_RO_OFFSET 0\n",
	"#define STAGE_FRAGMENT\n"
	"#define F_OPENGL_STORAGE_RO_OFFSET 0\n",
	"#define STAGE_COMPUTE\n"
	"#define F_OPENGL_STORAGE_RO_OFFSET 8\n"
};

// Native Vulkan binding macros:
//   VS: set 0 = samplers/textures, set 1 = UBOs
//   FS: set 2 = samplers/textures, set 3 = UBOs
//   Graphics storage buffers: set 4
//   Compute: set 1 = RW storage buffers, set 2 = UBOs, set 3 = RO storage buffers, set 4 = RW storage textures
static constexpr const char* SHADER_STAGE_HEADERS_VULKAN[F_GPU_MAX_SHADER_STAGES] = {
	"#define STAGE_VERTEX\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=1, binding=index) uniform Name\n"
	"#define F_STORAGE_RO(index, Name) layout(std430, set=4, binding=index) readonly buffer Name\n",

	"#define STAGE_FRAGMENT\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=2, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=3, binding=index) uniform Name\n"
	"#define F_STORAGE_RO(index, Name) layout(std430, set=4, binding=index) readonly buffer Name\n",

	"#define STAGE_COMPUTE\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=2, binding=index) uniform Name\n"
	"#define F_STORAGE_RW(index, Name) layout(std430, set=1, binding=index) buffer Name\n"
	"#define F_STORAGE_RO(index, Name) layout(std430, set=3, binding=index) readonly buffer Name\n"
	"#define F_STORAGE_TEXTURE_RW(index, Format, Name) layout(Format, set=4, binding=index) uniform image2D Name\n"
};

// ----------------------------------------------------------------
// Struct:		FGLSlangLibraryInitializer
// Description:	Initializes and finalizes the GLSLang library
// ----------------------------------------------------------------
class FGLSlangLibraryInitializer
{
public:
	FGLSlangLibraryInitializer()
	{
		glslang::InitializeProcess();
	}
	~FGLSlangLibraryInitializer()
	{
		glslang::FinalizeProcess();
	}
};

// ----------------------------------------------------------------
// Function:	GetGlslangStage
// Description:	N/A
// ----------------------------------------------------------------
static EShLanguage GetGlslangStage(FGpuShaderStage Stage)
{
	switch (Stage)
	{
		case FGpuShaderStage::VERTEX:
			return EShLangVertex;
		case FGpuShaderStage::FRAGMENT:
			return EShLangFragment;
		case FGpuShaderStage::COMPUTE:
			return EShLangCompute;
	}

	F_BREAKPOINT;
	return EShLangCount;
}

// ----------------------------------------------------------------
// Function:	GetDenseBindingSlot
// Description:	Maps a global binding to its dense SDL stage-local slot
// ----------------------------------------------------------------
static uint32 GetDenseBindingSlot(uint32 BindingMask, int iBinding)
{
	return FCpu::PopCount32(BindingMask & ((1u << iBinding) - 1u));
}

// ----------------------------------------------------------------
// Function:	GetSDLBindingDefines
// Description:	Builds the per-stage global-to-dense binding map used by SDL SPIR-V
// ----------------------------------------------------------------
static FString GetSDLBindingDefines(const char* pPrefix, uint32 BindingMask, int nBindings)
{
	FString Defines;
	for (int iBinding = 0; iBinding < nBindings; iBinding++)
		Defines += FStringFormat("#define F_SDL_%s_BINDING_%d %u\n", pPrefix, iBinding, GetDenseBindingSlot(BindingMask, iBinding));

	return Defines;
}

// ----------------------------------------------------------------
// Function:	CompileShaderStage_GLSL_Vulkan
// Description:	Parses a GLSL shader stage for a Vulkan SPIR-V target
// ----------------------------------------------------------------
static FUniquePtr<glslang::TShader> CompileShaderStage_GLSL_Vulkan(const FGpuShaderSource& Source, FGpuShaderStage Stage, const FString& Header, const char* pStageHeader, const FString& FlagDefineString, EShMessages Messages)
{
	const EShLanguage GlslangStage = GetGlslangStage(Stage);
	const char* aSourceCodes[] = {
		Header.GetPtr(),
		pStageHeader,
		FlagDefineString.GetPtr(),
		Source.m_aSource[int(Stage)].GetPtr()
	};

	FUniquePtr<glslang::TShader> Shader(new glslang::TShader(GlslangStage));
	Shader->setStrings(aSourceCodes, F_ARRAY_LENGTH(aSourceCodes));

	Shader->setEnvInput(glslang::EShSourceGlsl, GlslangStage, glslang::EShClientVulkan, GLSL_VERSION);
	Shader->setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_0);
	Shader->setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);

	if (!Shader->parse(GetDefaultResources(), GLSL_VERSION, false, Messages))
	{
		FLog::Error("[FGpuShaderCompiler] glslang failed to parse shader source");
		FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Shader->getInfoLog());
		return nullptr;
	}

	return Shader;
}

// ----------------------------------------------------------------
// Function:	ConvertShaderProgramToSPIRV
// Description:	Converts a linked shader stage to SPIR-V bytecode
// ----------------------------------------------------------------
static void ConvertShaderProgramToSPIRV(const glslang::TProgram& ShaderProgram, FGpuShaderStage Stage, FArray<uint8>& rByteCode)
{
	const glslang::TIntermediate* pIntermediate = ShaderProgram.getIntermediate(GetGlslangStage(Stage));
	if (pIntermediate == nullptr)
		return;

	std::vector<unsigned int> ByteCode;
	glslang::GlslangToSpv(*pIntermediate, ByteCode);

	const int ByteCodeSize = int(ByteCode.size() * 4);
	rByteCode.SetNum(ByteCodeSize);
	FMemory::Copy(rByteCode.GetPtr(), ByteCode.data(), ByteCodeSize);
}

// ----------------------------------------------------------------
// Function:	BuildShaderReflection_GLSL_Vulkan
// Description:	Extracts and validates per-stage shader reflection
// ----------------------------------------------------------------
static bool BuildShaderReflection_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderStage Stage, const glslang::TProgram& ShaderProgram, bool bValidateStorageBindings, FGpuShaderReflection& rReflection)
{
	static constexpr const char* SHADER_STAGE_NAMES[F_GPU_MAX_SHADER_STAGES] = {
		"vertex",
		"fragment",
		"compute"
	};

	const int iStage = int(Stage);
	const char* pShaderStageName = SHADER_STAGE_NAMES[iStage];
	const EShLanguage GlslangStage = GetGlslangStage(Stage);
	rReflection = {};

	// Track the global UBO binding slots this stage references
	for (int i = 0; i < ShaderProgram.getNumUniformBlocks(); ++i)
	{
		const auto& Block = ShaderProgram.getUniformBlock(i);
		if (Block.stages & (1 << GlslangStage))
		{
			const int Binding = Block.getBinding();
			if (Binding < 0 || Binding >= F_GPU_MAX_CONSTANT_BINDINGS)
			{
				FLog::Error("[FGpuShaderCompiler] Uniform buffer binding out of range: shader='%s' combination=%d stage=%s binding=%d max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageName, Binding, F_GPU_MAX_CONSTANT_BINDINGS - 1);
				return false;
			}

			rReflection.m_UniformBufferMask |= 1u << Binding;
		}
	}

	rReflection.m_nUniformBuffers = FCpu::PopCount32(rReflection.m_UniformBufferMask);

	bool aReadOnlyStorageBufferBindings[F_GPU_MAX_STORAGE_BINDINGS] = {};
	bool aReadWriteStorageBufferBindings[F_GPU_MAX_STORAGE_BINDINGS] = {};

	// Counts rather than binding spaces, SDL derives the binding from the resource counts before them
	for (int i = 0; i < ShaderProgram.getNumBufferBlocks(); ++i)
	{
		const auto& Block = ShaderProgram.getBufferBlock(i);
		if (!(Block.stages & (1 << GlslangStage)))
			continue;

		const glslang::TType* pBlockType = Block.getType();
		const bool bReadOnly = pBlockType != nullptr && pBlockType->getQualifier().readonly;
		uint32& rnBuffers = bReadOnly ? rReflection.m_nReadOnlyStorageBuffers : rReflection.m_nReadWriteStorageBuffers;
		bool* pBindings = bReadOnly ? aReadOnlyStorageBufferBindings : aReadWriteStorageBufferBindings;
		rnBuffers++;

		if (bValidateStorageBindings)
		{
			const int Binding = Block.getBinding();
			if (Binding < 0 || Binding >= F_GPU_MAX_STORAGE_BINDINGS)
			{
				FLog::Error("[FGpuShaderCompiler] %s storage buffer binding out of range: shader='%s' combination=%d stage=%s binding=%d max=%d", bReadOnly ? "Read-only" : "Read-write", Source.m_Name.GetPtr(), Combination, pShaderStageName, Binding, F_GPU_MAX_STORAGE_BINDINGS - 1);
				return false;
			}

			pBindings[Binding] = true;
		}
	}

	// Bounds the attrib slots the drivers walk when binding and guards the SDL target the checks above skip
	if (rReflection.m_nReadOnlyStorageBuffers > uint32(F_GPU_MAX_STORAGE_BINDINGS))
	{
		FLog::Error("[FGpuShaderCompiler] Too many read-only storage buffers: shader='%s' combination=%d stage=%s count=%u max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageName, rReflection.m_nReadOnlyStorageBuffers, F_GPU_MAX_STORAGE_BINDINGS);
		return false;
	}
	if (rReflection.m_nReadWriteStorageBuffers > uint32(F_GPU_MAX_STORAGE_BINDINGS))
	{
		FLog::Error("[FGpuShaderCompiler] Too many read-write storage buffers: shader='%s' combination=%d stage=%s count=%u max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageName, rReflection.m_nReadWriteStorageBuffers, F_GPU_MAX_STORAGE_BINDINGS);
		return false;
	}

	// SDL packs each storage buffer class by count, so holes in either index range cannot be expressed
	if (bValidateStorageBindings)
	{
		for (uint32 iBinding = 0; iBinding < rReflection.m_nReadOnlyStorageBuffers; iBinding++)
		{
			if (!aReadOnlyStorageBufferBindings[iBinding])
			{
				FLog::Error("[FGpuShaderCompiler] Read-only storage buffer bindings must be dense from 0: shader='%s' combination=%d stage=%s missing=%u", Source.m_Name.GetPtr(), Combination, pShaderStageName, iBinding);
				return false;
			}
		}
		for (uint32 iBinding = 0; iBinding < rReflection.m_nReadWriteStorageBuffers; iBinding++)
		{
			if (!aReadWriteStorageBufferBindings[iBinding])
			{
				FLog::Error("[FGpuShaderCompiler] Read-write storage buffer bindings must be dense from 0: shader='%s' combination=%d stage=%s missing=%u", Source.m_Name.GetPtr(), Combination, pShaderStageName, iBinding);
				return false;
			}
		}
	}

	bool aReadWriteStorageTextureBindings[F_GPU_MAX_TEXTURE_BINDINGS] = {};

	// Binding space, not a count, a permutation that leaves a slot unused must still reserve it
	for (int i = 0; i < ShaderProgram.getNumUniformVariables(); ++i)
	{
		const auto& Uniform = ShaderProgram.getUniform(i);
		if (!(Uniform.stages & (1 << GlslangStage)))
			continue;

		const auto* pType = Uniform.getType();
		if (pType == nullptr)
			continue;

		if (pType->getBasicType() == glslang::EbtSampler)
		{
			const glslang::TSampler& Sampler = pType->getSampler();
			const int ElementCount = pType->isArray() ? pType->getCumulativeArraySize() : 1;
			const int Binding = Uniform.getBinding();
			if (Binding < 0 || Binding + ElementCount > F_GPU_MAX_TEXTURE_BINDINGS)
			{
				FLog::Error("[FGpuShaderCompiler] Sampler binding out of range: shader='%s' combination=%d stage=%s binding=%d count=%d max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageName, Binding, ElementCount, F_GPU_MAX_TEXTURE_BINDINGS - 1);
				return false;
			}

			if (Sampler.isImage())
			{
				if (Stage != FGpuShaderStage::COMPUTE)
				{
					FLog::Error("[FGpuShaderCompiler] Read-write storage textures are compute-only: shader='%s' combination=%d stage=%s", Source.m_Name.GetPtr(), Combination, pShaderStageName);
					return false;
				}

				rReflection.m_nReadWriteStorageTextures = FMax(rReflection.m_nReadWriteStorageTextures, uint32(Binding + ElementCount));
				for (int iElement = 0; iElement < ElementCount; iElement++)
					aReadWriteStorageTextureBindings[Binding + iElement] = true;
			}
			else
			{
				rReflection.m_nSamplers = FMax(rReflection.m_nSamplers, uint32(Binding + ElementCount));
				for (int iElement = 0; iElement < ElementCount; iElement++)
					rReflection.m_SamplerMask |= 1u << (Binding + iElement);
			}
		}
	}

	if (bValidateStorageBindings)
	{
		for (uint32 iBinding = 0; iBinding < rReflection.m_nReadWriteStorageTextures; iBinding++)
		{
			if (!aReadWriteStorageTextureBindings[iBinding])
			{
				FLog::Error("[FGpuShaderCompiler] Read-write storage texture bindings must be dense from 0: shader='%s' combination=%d stage=%s missing=%u", Source.m_Name.GetPtr(), Combination, pShaderStageName, iBinding);
				return false;
			}
		}
	}

	if (Stage == FGpuShaderStage::COMPUTE)
	{
		rReflection.m_LocalSizeX = uint32(ShaderProgram.getLocalSize(0));
		rReflection.m_LocalSizeY = uint32(ShaderProgram.getLocalSize(1));
		rReflection.m_LocalSizeZ = uint32(ShaderProgram.getLocalSize(2));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FinalizeSDLShaderReflection
// Description:	Validates SDL-local bindings and restores global binding masks
// ----------------------------------------------------------------
static bool FinalizeSDLShaderReflection(const FGpuShaderSource& Source, int Combination, FGpuShaderStage Stage, const FGpuShaderReflection& NativeReflection, FGpuShaderReflection& rReflection)
{
	static constexpr const char* SHADER_STAGE_NAMES[F_GPU_MAX_SHADER_STAGES] = {
		"vertex",
		"fragment",
		"compute"
	};

	const char* pShaderStageName = SHADER_STAGE_NAMES[int(Stage)];
	const uint32 DenseSamplerMask = (1u << rReflection.m_nSamplers) - 1u;
	if (rReflection.m_SamplerMask != DenseSamplerMask)
	{
		FLog::Error("[FGpuShaderCompiler] SDL sampler bindings are not dense: shader='%s' combination=%d stage=%s mask=0x%X expected=0x%X", Source.m_Name.GetPtr(), Combination, pShaderStageName, rReflection.m_SamplerMask, DenseSamplerMask);
		return false;
	}

	const uint32 DenseMask = (1u << NativeReflection.m_nUniformBuffers) - 1u;
	if (rReflection.m_UniformBufferMask != DenseMask)
	{
		FLog::Error("[FGpuShaderCompiler] SDL uniform buffer bindings are not dense: shader='%s' combination=%d stage=%s mask=0x%X expected=0x%X", Source.m_Name.GetPtr(), Combination, pShaderStageName, rReflection.m_UniformBufferMask, DenseMask);
		return false;
	}
	if (rReflection.m_nReadOnlyStorageBuffers != NativeReflection.m_nReadOnlyStorageBuffers ||
		rReflection.m_nReadWriteStorageBuffers != NativeReflection.m_nReadWriteStorageBuffers ||
		rReflection.m_nReadWriteStorageTextures != NativeReflection.m_nReadWriteStorageTextures)
	{
		FLog::Error("[FGpuShaderCompiler] SDL storage resource reflection mismatch: shader='%s' combination=%d stage=%s", Source.m_Name.GetPtr(), Combination, pShaderStageName);
		return false;
	}

	rReflection.m_nUniformBuffers = NativeReflection.m_nUniformBuffers;
	rReflection.m_UniformBufferMask = NativeReflection.m_UniformBufferMask;
	rReflection.m_SamplerMask = NativeReflection.m_SamplerMask;
	return true;
}

// ----------------------------------------------------------------
// Function:	BuildSDLStageHeaders
// Description:	Builds GLSL headers that map global bindings to SDL-local bindings
// ----------------------------------------------------------------
static void BuildSDLStageHeaders(const FGpuShaderIR& NativeIR, FString* pStageHeaders)
{
	const FGpuShaderReflection& VertexReflection = NativeIR.GetStageReflection(FGpuShaderStage::VERTEX);
	const FGpuShaderReflection& FragmentReflection = NativeIR.GetStageReflection(FGpuShaderStage::FRAGMENT);
	const FGpuShaderReflection& ComputeReflection = NativeIR.GetStageReflection(FGpuShaderStage::COMPUTE);
	const FString VertexSamplerBindingDefines = GetSDLBindingDefines("SAMPLER", VertexReflection.m_SamplerMask, F_GPU_MAX_TEXTURE_BINDINGS);
	const FString VertexUniformBindingDefines = GetSDLBindingDefines("UNIFORM", VertexReflection.m_UniformBufferMask, F_GPU_MAX_CONSTANT_BINDINGS);
	const FString FragmentSamplerBindingDefines = GetSDLBindingDefines("SAMPLER", FragmentReflection.m_SamplerMask, F_GPU_MAX_TEXTURE_BINDINGS);
	const FString FragmentUniformBindingDefines = GetSDLBindingDefines("UNIFORM", FragmentReflection.m_UniformBufferMask, F_GPU_MAX_CONSTANT_BINDINGS);
	const FString ComputeSamplerBindingDefines = GetSDLBindingDefines("SAMPLER", ComputeReflection.m_SamplerMask, F_GPU_MAX_TEXTURE_BINDINGS);
	const FString ComputeUniformBindingDefines = GetSDLBindingDefines("UNIFORM", ComputeReflection.m_UniformBufferMask, F_GPU_MAX_CONSTANT_BINDINGS);
	pStageHeaders[int(FGpuShaderStage::VERTEX)].Format(
		"#define STAGE_VERTEX\n"
		"%s"
		"%s"
		"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=F_SDL_SAMPLER_BINDING_##index) uniform Type Name\n"
		"#define F_UNIFORM(index, Name) layout(set=1, binding=F_SDL_UNIFORM_BINDING_##index) uniform Name\n"
		"#define F_STORAGE_RO(index, Name) layout(std430, set=0, binding=(%u + index)) readonly buffer Name\n",
		VertexSamplerBindingDefines.GetPtr(), VertexUniformBindingDefines.GetPtr(), FCpu::PopCount32(VertexReflection.m_SamplerMask));
	pStageHeaders[int(FGpuShaderStage::FRAGMENT)].Format(
		"#define STAGE_FRAGMENT\n"
		"%s"
		"%s"
		"#define F_SAMPLER(index, Type, Name) layout(set=2, binding=F_SDL_SAMPLER_BINDING_##index) uniform Type Name\n"
		"#define F_UNIFORM(index, Name) layout(set=3, binding=F_SDL_UNIFORM_BINDING_##index) uniform Name\n"
		"#define F_STORAGE_RO(index, Name) layout(std430, set=2, binding=(%u + index)) readonly buffer Name\n",
		FragmentSamplerBindingDefines.GetPtr(), FragmentUniformBindingDefines.GetPtr(), FCpu::PopCount32(FragmentReflection.m_SamplerMask));
	// Read-only storage textures are intentionally represented by sampled textures for now
	// If added later SDL packs them in set 0 between sampled textures and read-only storage buffers
	pStageHeaders[int(FGpuShaderStage::COMPUTE)].Format(
		"#define STAGE_COMPUTE\n"
		"%s"
		"%s"
		"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=F_SDL_SAMPLER_BINDING_##index) uniform Type Name\n"
		"#define F_UNIFORM(index, Name) layout(set=2, binding=F_SDL_UNIFORM_BINDING_##index) uniform Name\n"
		"#define F_STORAGE_RW(index, Name) layout(std430, set=1, binding=(%u + index)) buffer Name\n"
		"#define F_STORAGE_RO(index, Name) layout(std430, set=0, binding=(%u + index)) readonly buffer Name\n"
		"#define F_STORAGE_TEXTURE_RW(index, Format, Name) layout(Format, set=1, binding=index) uniform image2D Name\n",
		ComputeSamplerBindingDefines.GetPtr(), ComputeUniformBindingDefines.GetPtr(), ComputeReflection.m_nReadWriteStorageTextures, FCpu::PopCount32(ComputeReflection.m_SamplerMask));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuShaderCompiler
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderCompiler::FGpuShaderCompiler()
{
	static FGLSlangLibraryInitializer GLSlangInitializer;

	const FString AttribHeader = FStringFormat(
		"#define F_VATTRIB_POSITION %d\n"
		"#define F_VATTRIB_NORMAL %d\n"
		"#define F_VATTRIB_TANGENT %d\n"
		"#define F_VATTRIB_TEXCOORD0 %d\n"
		"#define F_VATTRIB_TEXCOORD1 %d\n"
		"#define F_VATTRIB_COLOR %d\n",
		F_GPU_VATTRIB_POSITION,
		F_GPU_VATTRIB_NORMAL,
		F_GPU_VATTRIB_TANGENT,
		F_GPU_VATTRIB_TEXCOORD0,
		F_GPU_VATTRIB_TEXCOORD1,
		F_GPU_VATTRIB_COLOR
	);

	m_HeaderOpenGL = 
		"layout(std140) uniform;\n"
		"precision highp float;\n"
		"#if __VERSION__ >= 410\n"
		"#	define F_LOCATION(index) layout(location = index)\n"
		"#else\n"
		"#	define F_LOCATION(index)\n"
		"#endif\n"
		"#if __VERSION__ >= 420\n"
		"#	define F_SAMPLER(index, Type, Name) layout(binding = index) uniform Type Name\n"
		"#	define F_UNIFORM(index, Name) layout(binding = index) uniform Name\n"
		"#	define F_STORAGE_RW(index, Name) layout(std430, binding = index) buffer Name\n"
		"#	define F_STORAGE_RO(index, Name) layout(std430, binding = (F_OPENGL_STORAGE_RO_OFFSET + index)) readonly buffer Name\n"
		"#	define F_STORAGE_TEXTURE_RW(index, Format, Name) layout(Format, binding = index) uniform image2D Name\n"
		"#else\n"
		"#	define F_SAMPLER(index, Type, Name) uniform Type Name\n"
		"#	define F_UNIFORM(index, Name) uniform Name\n"
		"#	define F_STORAGE_RW(index, Name) layout(std430) buffer Name\n"
		"#	define F_STORAGE_RO(index, Name) layout(std430) readonly buffer Name\n"
		"#	define F_STORAGE_TEXTURE_RW(index, Format, Name) layout(Format) uniform image2D Name\n"
		"#endif\n"
		"#define F_VERTEX_ID gl_VertexID\n"
		"#define F_INSTANCE_ID gl_InstanceID\n"
		"#define F_FRAMEBUFFER_UV(tc) vec2((tc).x, 1.0 - (tc).y)\n"
		+ AttribHeader;

	// Shared by both SPIR-V targets, only the storage buffer placement differs between them
	const FString HeaderVulkanCommon =
		"#version " F_TO_STRING(GLSL_VERSION) "\n"
		"layout(std140) uniform;\n"
		"precision highp float;\n"
		"#define F_LOCATION(index) layout(location = index)\n"
		"#define F_VERTEX_ID gl_VertexIndex\n"
		"#define F_INSTANCE_ID gl_InstanceIndex\n"
		"#define F_FRAMEBUFFER_UV(tc) (tc)\n"
		"#define F_SUPPORTS_HARDWARE_PCF\n"
		+ AttribHeader;

	m_HeaderVulkan = HeaderVulkanCommon;
	m_HeaderVulkanSDL = HeaderVulkanCommon;
}

// ----------------------------------------------------------------
// Function:	CompileShaderSource_GLSL_OpenGL
// Description:	The source gets the version of its target, which must match the context version of the OpenGL driver using it
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileShaderSource_GLSL_OpenGL(const FGpuShaderSource& Source, int Combination, FGpuShaderFormat Format, FGpuShaderBinary& rBinary)
{
	F_ASSERT(Format == FGpuShaderFormat::OPENGL3 || Format == FGpuShaderFormat::OPENGL4);

	FGpuShaderIR& rIR = rBinary.GetIR(Format, Combination);

	const int Version = Format == FGpuShaderFormat::OPENGL3 ? 330 : 460;
	const FString Header = FStringFormat("#version %d core\n", Version) + m_HeaderOpenGL;
	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FUniquePtr<glslang::TShader> aShaders[F_GPU_MAX_SHADER_STAGES];
	glslang::TProgram Program;

	FString FinalSourceCode;
	FinalSourceCode.Reserve(4095);

	bool bSuccess = false;

	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		const FString& SourceCode = Source.m_aSource[iStage];
		if (SourceCode.IsEmpty())
			continue;

		// The driver compiles the source as it is stored, so this is also what glslang parses
		FinalSourceCode = Header;
		FinalSourceCode += SHADER_STAGE_HEADERS[iStage];
		FinalSourceCode += FlagDefineString;
		FinalSourceCode += SourceCode;

		rIR.m_aByteCode[iStage].SetNum(FinalSourceCode.GetLength());
		FMemory::Copy(rIR.m_aByteCode[iStage].GetPtr(), FinalSourceCode.GetPtr(), FinalSourceCode.GetLength());

		// Pass the parts as separate strings so glslang reports line numbers within the shader source
		const char* aSourceCodes[] = {
			Header.GetPtr(),
			SHADER_STAGE_HEADERS[iStage],
			FlagDefineString.GetPtr(),
			SourceCode.GetPtr()
		};

		// No client or target environment is set, which parses desktop GLSL as an OpenGL driver does
		FUniquePtr<glslang::TShader> Shader(new glslang::TShader(GetGlslangStage(FGpuShaderStage(iStage))));
		Shader->setStrings(aSourceCodes, F_ARRAY_LENGTH(aSourceCodes));

		if (!Shader->parse(GetDefaultResources(), Version, false, EShMsgDefault))
		{
			FLog::Error("[FGpuShaderCompiler] glslang failed to parse shader source as GLSL %d", Version);
			FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Shader->getInfoLog());
			return false;
		}

		Program.addShader(Shader.GetPtr());
		aShaders[iStage] = FMove(Shader);
		bSuccess = true;
	}

	if (!bSuccess)
		return false;

	if (!Program.link(EShMsgDefault))
	{
		FLog::Error("[FGpuShaderCompiler] glslang failed to link program as GLSL %d", Version);
		FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Program.getInfoLog());
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileShaderSource_GLSL_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileShaderSource_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary)
{
	FGpuShaderIR& rIR = rBinary.GetIR(FGpuShaderFormat::SPIR_V, Combination);

	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FUniquePtr<glslang::TShader> aShaders[F_GPU_MAX_SHADER_STAGES];

	EShMessages Messages{ EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules };
	glslang::TProgram Program;

	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		const FGpuShaderStage Stage = FGpuShaderStage(iStage);
		if (Source.m_aSource[iStage].IsEmpty())
			continue;

		FUniquePtr<glslang::TShader> Shader = CompileShaderStage_GLSL_Vulkan(Source, Stage, m_HeaderVulkan, SHADER_STAGE_HEADERS_VULKAN[iStage], FlagDefineString, Messages);
		if (Shader == nullptr)
			return false;

		Program.addShader(Shader.GetPtr());
		aShaders[iStage] = FMove(Shader);
	}

	if (!Program.link(Messages))
	{
		FLog::Error("[FGpuShaderCompiler] glslang failed to link program");
		FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Program.getInfoLog());
		return false;
	}

	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		ConvertShaderProgramToSPIRV(Program, FGpuShaderStage(iStage), rIR.m_aByteCode[iStage]);

	if (Program.buildReflection(EShReflectionSeparateBuffers))
	{
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		{
			if (rIR.m_aByteCode[iStage].IsEmpty())
				continue;

			if (!BuildShaderReflection_GLSL_Vulkan(Source, Combination, FGpuShaderStage(iStage), Program, true, rIR.m_aReflection[iStage]))
				return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileShaderSource_GLSL_VulkanSDL
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileShaderSource_GLSL_VulkanSDL(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary, const FGpuShaderIR& NativeIR)
{
	FGpuShaderIR& rIR = rBinary.GetIR(FGpuShaderFormat::SPIR_V_SDL, Combination);

	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FString aSDLStageHeaders[F_GPU_MAX_SHADER_STAGES];
	BuildSDLStageHeaders(NativeIR, aSDLStageHeaders);

	FUniquePtr<glslang::TShader> aShaders[F_GPU_MAX_SHADER_STAGES];

	EShMessages Messages{ EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules };
	glslang::TProgram aSDLStagePrograms[F_GPU_MAX_SHADER_STAGES];

	// Compile each shader stage
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		const FString& SourceCode = Source.m_aSource[iStage];
		if (SourceCode.IsNonEmpty())
		{
			FUniquePtr<glslang::TShader> Shader = CompileShaderStage_GLSL_Vulkan(Source, FGpuShaderStage(iStage), m_HeaderVulkanSDL, aSDLStageHeaders[iStage].GetPtr(), FlagDefineString, Messages);
			if (Shader == nullptr)
				return false;

			aSDLStagePrograms[iStage].addShader(Shader.GetPtr());
			aShaders[iStage] = FMove(Shader);
		}
	}

	// Link
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
	{
		if (aShaders[iStage] == nullptr || aSDLStagePrograms[iStage].link(Messages))
			continue;

		FLog::Error("[FGpuShaderCompiler] glslang failed to link shader stage");
		FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), aSDLStagePrograms[iStage].getInfoLog());
		return false;
	}

	// Convert to SPIR-V
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		ConvertShaderProgramToSPIRV(aSDLStagePrograms[iStage], FGpuShaderStage(iStage), rIR.m_aByteCode[iStage]);

	bool bBuiltReflection = true;
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
	{
		if (rIR.m_aByteCode[iStage].IsNonEmpty())
			bBuiltReflection &= aSDLStagePrograms[iStage].buildReflection(EShReflectionSeparateBuffers);
	}

	if (bBuiltReflection)
	{
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		{
			if (rIR.m_aByteCode[iStage].IsEmpty())
				continue;

			const FGpuShaderStage Stage = FGpuShaderStage(iStage);
			FGpuShaderReflection& rReflection = rIR.m_aReflection[iStage];
			if (!BuildShaderReflection_GLSL_Vulkan(Source, Combination, Stage, aSDLStagePrograms[iStage], false, rReflection))
				return false;
			if (!FinalizeSDLShaderReflection(Source, Combination, Stage, NativeIR.GetStageReflection(Stage), rReflection))
				return false;
		}
	}

	return true;
}
