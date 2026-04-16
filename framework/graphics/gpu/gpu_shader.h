// ----------------------------------------------------------------
// File: gpu_shader.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include "gpu_types.h"

constexpr inline int F_GPU_MAX_SHADER_LANGUAGES		= 1;	// Must match FGpuShaderLanguage
constexpr inline int F_GPU_MAX_SHADER_FORMATS		= 2;	// Must match FGpuShaderFormat
constexpr inline int F_GPU_MAX_SHADER_STAGES		= 3;	// Must match FGpuShaderStage

// Shader languages
enum class FGpuShaderLanguage : uint8
{
	GLSL
};

// Shader IR formats
enum class FGpuShaderFormat : uint8
{
	OPENGL,
	SPIR_V
};

// Shader stages
enum class FGpuShaderStage : uint8
{
	VERTEX,
	FRAGMENT,
	COMPUTE
};

// ----------------------------------------------------------------
// Struct:		FGpuShaderSource
// Description:	Contains shader source code for all stages
// ----------------------------------------------------------------
struct FGpuShaderSource
{
	// Shader name
	FString m_Name;
	// Source code for each stage
	FString m_aSource[F_GPU_MAX_SHADER_STAGES];
	// Shader language
	FGpuShaderLanguage m_Language;
	// Combination flags
	FArray<FString> m_Flags;
};

// ----------------------------------------------------------------
// Struct:		FGpuShaderReflection
// Description:	Contains reflection data for a compiled shader
// ----------------------------------------------------------------
struct FGpuShaderReflection
{
	// Number of samplers used
	uint32 m_nSamplers = 0;
	// Number of storage buffers used
	uint32 m_nStorageBuffers = 0;
	// Number of storage textures used
	uint32 m_nStorageTextures = 0;
	// Number of uniform buffers used
	uint32 m_nUniformBuffers = 0;
	// Compute local workgroup size X
	uint32 m_LocalSizeX = 1;
	// Compute local workgroup size Y
	uint32 m_LocalSizeY = 1;
	// Compute local workgroup size Z
	uint32 m_LocalSizeZ = 1;
};

// ----------------------------------------------------------------
// Struct:		FGpuShaderIR
// Description:	Contains compiled shader code for all stages
// ----------------------------------------------------------------
struct FGpuShaderIR
{
	// Returns true if shader contains the specified stage
	bool ContainsStage(FGpuShaderStage Stage) const { return m_aByteCode[int(Stage)].IsNonEmpty(); }
	// Returns the bytecode for a specific stage
	const FArray<uint8>& GetByteCode(FGpuShaderStage Stage) const { return m_aByteCode[int(Stage)]; }
	// Returns the per-stage reflection data
	const FGpuShaderReflection& GetStageReflection(FGpuShaderStage Stage) const { return m_aReflection[int(Stage)]; }

	// Bytecode for each stage
	FArray<uint8> m_aByteCode[F_GPU_MAX_SHADER_STAGES];
	// Reflection data for each stage
	FGpuShaderReflection m_aReflection[F_GPU_MAX_SHADER_STAGES];
	// Shader format
	FGpuShaderFormat m_Format;
};

// ----------------------------------------------------------------
// Class:		FGpuShaderBinary
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderBinary
{
public:
	// Initialize
	void Initialize(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats);
	// Get shader binary name
	const FString& GetName() const { return m_Name; }
	// Returns the numbers of flag combinations
	int GetNumCombinations() const { return m_nCombinations; }

	// Get hash from shader name and combination
	uint64 GetUniqueKey(int Combination) const { return GetUniqueKey(m_NameHash, Combination); }
	// Get hash from shader name and combination
	static uint64 GetUniqueKey(uint32 NameHash, int Combination) { return uint64(NameHash) | (uint64(Combination) << 32); }

	// Returns true if shader was compiled for the specified format
	bool ContainsFormat(FGpuShaderFormat Format) const { return m_aIR[int(Format)].IsNonEmpty(); }
	// Returns the IR for a specific format
	FGpuShaderIR& GetIR(FGpuShaderFormat Format, int Combination) { return m_aIR[int(Format)][Combination]; }
	// Returns the IR for a specific format
	const FGpuShaderIR& GetIR(FGpuShaderFormat Format, int Combination) const { return m_aIR[int(Format)][Combination]; }

	// Deserialize
	friend class FReader& operator >> (FReader&, FGpuShaderBinary&);
	// Serialize
	friend class FWriter& operator << (FWriter&, const FGpuShaderBinary&);

private:
	// Compiled shader IR for each format and combination
	FArray<FGpuShaderIR> m_aIR[F_GPU_MAX_SHADER_FORMATS];
	// Shader name
	FString m_Name;
	// Hash of the shader name
	uint32 m_NameHash = 0;
	// Number of flag combinations
	int m_nCombinations = 0;
};

/*
// ----------------------------------------------------------------
// Class:		FGpuShader
// Description:	Runtime object representing a compiled shader
// ----------------------------------------------------------------
class FGpuShader
{
	//struct LBlendFunction
	//{
	//	FGpuBlendOperation m_Source;
	//	FGpuBlendOperation m_Destination;
	//};

	//struct LStencilFunction
	//{
	//	FGpuStencilOperation m_Fail : 4;
	//	FGpuStencilOperation m_ZFail : 4;
	//	FGpuStencilOperation m_ZPass : 4;
	//};

public:
	FGpuShader() = default;
	virtual ~FGpuShader() = default;

private:
	//LBlendFunction m_BlendFunction;
	//LStencilFunction m_StencilFunctionBack;
	//LStencilFunction m_StencilFunctionFront;

	//uint32 m_StencilMask;
};
*/
