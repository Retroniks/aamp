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

	m_HeaderVulkan = 
		"#version " F_TO_STRING(GLSL_VERSION) "\n"
		"layout(std140) uniform;\n"
		"precision highp float;\n"
		"#define F_LOCATION(index) layout(location = index)\n"
		"#define F_VERTEX_ID gl_VertexIndex\n"
		"#define F_INSTANCE_ID gl_InstanceIndex\n"
		"#define F_STORAGE_RO(index, Name) layout(std430, set=4, binding=index) readonly buffer Name\n"
		"#define F_FRAMEBUFFER_UV(tc) (tc)\n"
		"#define F_SUPPORTS_HARDWARE_PCF\n"
		+ AttribHeader;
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
bool FGpuShaderCompiler::CompileShaderSource_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary)
{
	FGpuShaderIR& rIR = rBinary.GetIR(FGpuShaderFormat::SPIR_V, Combination);

	const FString FlagDefineString = GetFlagDefinesString(Source, Combination);

	FUniquePtr<glslang::TShader> aShaders[F_GPU_MAX_SHADER_STAGES];

	EShMessages Messages{ EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules };
	glslang::TProgram Program;

	// Compile each shader stage
	for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
	{
		const FString& SourceCode = Source.m_aSource[iStage];
		if (SourceCode.IsNonEmpty())
		{
			const EShLanguage Stage = GetGlslangStage(FGpuShaderStage(iStage));
			const char* aSourceCodes[] = {
				m_HeaderVulkan.GetPtr(),
				pShaderStageHeaderVulkan[iStage],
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
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; ++iStage)
		{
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

			// Count SSBOs referenced by this stage
			for (int i = 0; i < Program.getNumBufferBlocks(); ++i)
			{
				const auto& Block = Program.getBufferBlock(i);
				if (Block.stages & (1 << GLStage))
					rReflection.m_nStorageBuffers++;
			}

			// Count samplers and storage textures referenced by this stage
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
					if (Sampler.isImage())
						rReflection.m_nStorageTextures += ElementCount;
					else
						rReflection.m_nSamplers += ElementCount;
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
