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

static const char* pShaderStageHeader[F_GPU_MAX_SHADER_STAGES] = {
	"#define STAGE_VERTEX\n",
	"#define STAGE_FRAGMENT\n",
	"#define STAGE_COMPUTE\n"
};

// Vulkan binding macros. Configured to match the expected layout in SDL GPU:
//   VS: set 0 = samplers/textures, set 1 = UBOs
//   FS: set 2 = samplers/textures, set 3 = UBOs
//   Graphics storage buffers: set 4
//   Compute: set 1 = storage buffers, set 2 = UBOs
static const char* pShaderStageHeaderVulkan[F_GPU_MAX_SHADER_STAGES] = {
	"#define STAGE_VERTEX\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=1, binding=index) uniform Name\n",

	"#define STAGE_FRAGMENT\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=2, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=3, binding=index) uniform Name\n",

	"#define STAGE_COMPUTE\n"
	"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=index) uniform Type Name\n"
	"#define F_UNIFORM(index, Name) layout(set=2, binding=index) uniform Name\n"
	"#define F_STORAGE_RW(index, Name) layout(std430, set=1, binding=index) buffer Name\n"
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
		"#	define F_STORAGE_RO(index, Name) layout(std430, binding = index) readonly buffer Name\n"
		"#else\n"
		"#	define F_SAMPLER(index, Type, Name) uniform Type Name\n"
		"#	define F_UNIFORM(index, Name) uniform Name\n"
		"#	define F_STORAGE_RW(index, Name) layout(std430) buffer Name\n"
		"#	define F_STORAGE_RO(index, Name) layout(std430) readonly buffer Name\n"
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

	m_HeaderVulkan = HeaderVulkanCommon
		+ "#define F_STORAGE_RO(index, Name) layout(std430, set=4, binding=index) readonly buffer Name\n";

	// The SDL target defines F_STORAGE_RO per stage instead, since its binding depends on the resource counts
	m_HeaderVulkanSDL = HeaderVulkanCommon;
}

// ----------------------------------------------------------------
// Function:	CompileShaderSource_GLSL_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileShaderSource_GLSL_OpenGL(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary)
{
	FGpuShaderIR& rIR = rBinary.GetIR(FGpuShaderFormat::OPENGL, Combination);

	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FString FinalSourceCode;
	FinalSourceCode.Reserve(4095);

	bool bSuccess = false;

	// For GLSL to OpenGL compilation, we can directly copy the source code into the bytecode array
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		const FString& SourceCode = Source.m_aSource[iStage];
		if (SourceCode.IsNonEmpty())
		{
			FinalSourceCode = m_HeaderOpenGL;
			FinalSourceCode += pShaderStageHeader[iStage];
			FinalSourceCode += FlagDefineString;
			FinalSourceCode += SourceCode;

			rIR.m_aByteCode[iStage].SetNum(FinalSourceCode.GetLength());
			FMemory::Copy(rIR.m_aByteCode[iStage].GetPtr(), FinalSourceCode.GetPtr(), FinalSourceCode.GetLength());
			bSuccess = true;
		}
	}

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	CompileShaderSource_GLSL_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileShaderSource_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary, FGpuShaderFormat Format, const FGpuShaderIR* pNativeIR)
{
	F_ASSERT(Format == FGpuShaderFormat::SPIR_V || Format == FGpuShaderFormat::SPIR_V_SDL);
	const bool bSDLTarget = Format == FGpuShaderFormat::SPIR_V_SDL;
	F_ASSERT(!bSDLTarget || pNativeIR != nullptr);

	FGpuShaderIR& rIR = rBinary.GetIR(Format, Combination);

	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FString aSDLStageHeaders[F_GPU_MAX_SHADER_STAGES];
	if (bSDLTarget)
	{
		const uint32 nVertexSamplers = pNativeIR->GetStageReflection(FGpuShaderStage::VERTEX).m_nSamplers;
		const uint32 nVertexStorageTextures = pNativeIR->GetStageReflection(FGpuShaderStage::VERTEX).m_nStorageTextures;
		const uint32 nFragmentSamplers = pNativeIR->GetStageReflection(FGpuShaderStage::FRAGMENT).m_nSamplers;
		const uint32 nFragmentStorageTextures = pNativeIR->GetStageReflection(FGpuShaderStage::FRAGMENT).m_nStorageTextures;
		aSDLStageHeaders[int(FGpuShaderStage::VERTEX)].Format(
			"#define STAGE_VERTEX\n"
			"#define F_SAMPLER(index, Type, Name) layout(set=0, binding=index) uniform Type Name\n"
			"#define F_UNIFORM(index, Name) layout(set=1, binding=index) uniform Name\n"
			"#define F_STORAGE_RO(index, Name) layout(std430, set=0, binding=(%u + index)) readonly buffer Name\n",
			nVertexSamplers + nVertexStorageTextures);
		aSDLStageHeaders[int(FGpuShaderStage::FRAGMENT)].Format(
			"#define STAGE_FRAGMENT\n"
			"#define F_SAMPLER(index, Type, Name) layout(set=2, binding=index) uniform Type Name\n"
			"#define F_UNIFORM(index, Name) layout(set=3, binding=index) uniform Name\n"
			"#define F_STORAGE_RO(index, Name) layout(std430, set=2, binding=(%u + index)) readonly buffer Name\n",
			nFragmentSamplers + nFragmentStorageTextures);

		// Compute layouts already match SDL, so the native bytecode and reflection carry over unchanged
		rIR.m_aByteCode[int(FGpuShaderStage::COMPUTE)] = pNativeIR->m_aByteCode[int(FGpuShaderStage::COMPUTE)];
		rIR.m_aReflection[int(FGpuShaderStage::COMPUTE)] = pNativeIR->m_aReflection[int(FGpuShaderStage::COMPUTE)];
	}

	FUniquePtr<glslang::TShader> aShaders[F_GPU_MAX_SHADER_STAGES];

	EShMessages Messages{ EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules };
	glslang::TProgram Program;

	// Compile each shader stage
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		if (bSDLTarget && FGpuShaderStage(iStage) == FGpuShaderStage::COMPUTE)
			continue;

		const FString& SourceCode = Source.m_aSource[iStage];
		if (SourceCode.IsNonEmpty())
		{
			const EShLanguage Stage = GetGlslangStage(FGpuShaderStage(iStage));
			const char* aSourceCodes[] = {
				(bSDLTarget ? m_HeaderVulkanSDL : m_HeaderVulkan).GetPtr(),
				bSDLTarget ? aSDLStageHeaders[iStage].GetPtr() : pShaderStageHeaderVulkan[iStage],
				FlagDefineString.GetPtr(),
				SourceCode.GetPtr()
			};

			FUniquePtr<glslang::TShader> Shader(new glslang::TShader(Stage));
			Shader->setStrings(aSourceCodes, F_ARRAY_LENGTH(aSourceCodes));

			// Set the target environment to SPIR-V
			Shader->setEnvInput(glslang::EShSourceGlsl, Stage, glslang::EShClientVulkan, GLSL_VERSION);
			Shader->setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_0);
			Shader->setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);

			// Parse the shader
			if (!Shader->parse(GetDefaultResources(), GLSL_VERSION, false, Messages)) {
				FLog::Error("[FGpuShaderCompiler] glslang failed to parse shader source");
				FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Shader->getInfoLog());
				return false;
			}

			Program.addShader(Shader.GetPtr());
			aShaders[iStage] = Shader;
		}
	}

	// Link
	if (!Program.link(Messages)) {
		FLog::Error("[FGpuShaderCompiler] glslang failed to link program");
		FLog::Print("%s:\n%s", Source.m_Name.GetPtr(), Program.getInfoLog());
		return false;
	}

	// Convert to SPIR-V
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		if (bSDLTarget && FGpuShaderStage(iStage) == FGpuShaderStage::COMPUTE)
			continue;

		const EShLanguage Stage = GetGlslangStage(FGpuShaderStage(iStage));
		const glslang::TIntermediate* pIntermediate = Program.getIntermediate(Stage);

		if (pIntermediate)
		{
			std::vector<unsigned int> ByteCode;
			glslang::GlslangToSpv(*Program.getIntermediate(Stage), ByteCode);

			const int ByteCodeSize = int(ByteCode.size() * 4);
			rIR.m_aByteCode[iStage].SetNum(ByteCodeSize);
			FMemory::Copy(rIR.m_aByteCode[iStage].GetPtr(), ByteCode.data(), ByteCodeSize);
		}
	}

	if (Program.buildReflection(EShReflectionSeparateBuffers))
	{
		static const char* pShaderStageNames[F_GPU_MAX_SHADER_STAGES] = {
			"vertex",
			"fragment",
			"compute"
		};

		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		{
			if (bSDLTarget && FGpuShaderStage(iStage) == FGpuShaderStage::COMPUTE)
				continue;

			if (rIR.m_aByteCode[iStage].IsEmpty())
				continue;

			FGpuShaderReflection& rReflection = rIR.m_aReflection[iStage];
			rReflection = {};
			const EShLanguage GLStage = GetGlslangStage(FGpuShaderStage(iStage));

			// Count UBOs referenced by this stage
			for (int i = 0; i < Program.getNumUniformBlocks(); ++i)
			{
				const auto& Block = Program.getUniformBlock(i);
				if (Block.stages & (1 << GLStage))
					rReflection.m_nUniformBuffers = FMax(rReflection.m_nUniformBuffers, uint32(Block.getBinding() + 1));
			}

			bool aStorageBufferBindings[F_GPU_MAX_STORAGE_BINDINGS] = {};

			// A count rather than a binding space, SDL derives the binding from the two counts below it
			for (int i = 0; i < Program.getNumBufferBlocks(); ++i)
			{
				const auto& Block = Program.getBufferBlock(i);
				if (!(Block.stages & (1 << GLStage)))
					continue;

				rReflection.m_nStorageBuffers++;

				// The SDL target offsets these bindings, so only the native ones map to an attrib slot
				if (!bSDLTarget)
				{
					const int Binding = Block.getBinding();
					if (Binding < 0 || Binding >= F_GPU_MAX_STORAGE_BINDINGS)
					{
						FLog::Error("[FGpuShaderCompiler] Storage buffer binding out of range: shader='%s' combination=%d stage=%s binding=%d max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageNames[iStage], Binding, F_GPU_MAX_STORAGE_BINDINGS - 1);
						return false;
					}

					aStorageBufferBindings[Binding] = true;
				}
			}

			// Bounds the attrib slots the drivers walk when binding, and guards the SDL target the check above skips
			if (rReflection.m_nStorageBuffers > uint32(F_GPU_MAX_STORAGE_BINDINGS))
			{
				FLog::Error("[FGpuShaderCompiler] Too many storage buffers: shader='%s' combination=%d stage=%s count=%u max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageNames[iStage], rReflection.m_nStorageBuffers, F_GPU_MAX_STORAGE_BINDINGS);
				return false;
			}

			// SDL packs storage buffers by count behind the textures, so a hole in the used indices cannot be expressed
			if (!bSDLTarget)
			{
				for (uint32 iBinding = 0; iBinding < rReflection.m_nStorageBuffers; iBinding++)
				{
					if (!aStorageBufferBindings[iBinding])
					{
						FLog::Error("[FGpuShaderCompiler] Storage buffer bindings must be dense from 0: shader='%s' combination=%d stage=%s missing=%u", Source.m_Name.GetPtr(), Combination, pShaderStageNames[iStage], iBinding);
						return false;
					}
				}
			}

			// Binding space, not a count, a permutation that leaves a slot unused must still reserve it
			for (int i = 0; i < Program.getNumUniformVariables(); ++i)
			{
				const auto& Uniform = Program.getUniform(i);
				if (!(Uniform.stages & (1 << GLStage)))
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
						FLog::Error("[FGpuShaderCompiler] Sampler binding out of range: shader='%s' combination=%d stage=%s binding=%d count=%d max=%d", Source.m_Name.GetPtr(), Combination, pShaderStageNames[iStage], Binding, ElementCount, F_GPU_MAX_TEXTURE_BINDINGS - 1);
						return false;
					}

					if (Sampler.isImage())
						rReflection.m_nStorageTextures = FMax(rReflection.m_nStorageTextures, uint32(Binding + ElementCount));
					else
						rReflection.m_nSamplers = FMax(rReflection.m_nSamplers, uint32(Binding + ElementCount));
				}
			}

			// Extract compute local workgroup size
			if (FGpuShaderStage(iStage) == FGpuShaderStage::COMPUTE)
			{
				rReflection.m_LocalSizeX = uint32(Program.getLocalSize(0));
				rReflection.m_LocalSizeY = uint32(Program.getLocalSize(1));
				rReflection.m_LocalSizeZ = uint32(Program.getLocalSize(2));
			}
		}
	}

	return true;
}
