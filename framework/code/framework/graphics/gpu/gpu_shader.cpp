// ----------------------------------------------------------------
// File: gpu_shader.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/path.h>
#include <framework/base/container/serialize.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/serialize.h>
#include "gpu_shader.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	N/A
// ----------------------------------------------------------------
static FReader& operator >> (FReader& rReader, FGpuShaderReflection& rReflection)
{
	rReader >> rReflection.m_nUniformBuffers;
	rReader >> rReflection.m_UniformBufferMask;
	rReader >> rReflection.m_nReadOnlyStorageBuffers;
	rReader >> rReflection.m_nReadWriteStorageBuffers;
	rReader >> rReflection.m_nReadWriteStorageTextures;
	rReader >> rReflection.m_nSamplers;
	rReader >> rReflection.m_SamplerMask;
	rReader >> rReflection.m_LocalSizeX;
	rReader >> rReflection.m_LocalSizeY;
	rReader >> rReflection.m_LocalSizeZ;
	return rReader;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
static FWriter& operator << (FWriter& rWriter, const FGpuShaderReflection& Reflection)
{
	rWriter << Reflection.m_nUniformBuffers;
	rWriter << Reflection.m_UniformBufferMask;
	rWriter << Reflection.m_nReadOnlyStorageBuffers;
	rWriter << Reflection.m_nReadWriteStorageBuffers;
	rWriter << Reflection.m_nReadWriteStorageTextures;
	rWriter << Reflection.m_nSamplers;
	rWriter << Reflection.m_SamplerMask;
	rWriter << Reflection.m_LocalSizeX;
	rWriter << Reflection.m_LocalSizeY;
	rWriter << Reflection.m_LocalSizeZ;
	return rWriter;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	N/A
// ----------------------------------------------------------------
static FReader& operator >> (FReader& rReader, FGpuShaderIR& rIR)
{
	rReader >> rIR.m_aByteCode;
	rReader >> rIR.m_aReflection;
	rReader >> rIR.m_Format;
	return rReader;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
static FWriter& operator << (FWriter& rWriter, const FGpuShaderIR& IR)
{
	rWriter << IR.m_aByteCode;
	rWriter << IR.m_aReflection;
	rWriter << IR.m_Format;
	return rWriter;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FGpuShaderBinary::Initialize(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats)
{
	FPath ShaderHashName = FPath::ConstructFilename(Source.m_Name);
	ShaderHashName.StripDirectories();
	ShaderHashName.StripFileExtension();

	m_Name = Source.m_Name;
	m_NameHash = FHash32(ShaderHashName.GetPosixString());
	F_ASSERT_MSG(Source.m_Flags.GetNum() <= F_GPU_MAX_SHADER_FLAGS, "Shader has too many combination flags");
	m_nCombinations = 1 << Source.m_Flags.GetNum();

	for (FArray<FGpuShaderIR>& IRs : m_aIR)
		IRs.Clear();

	for (const FGpuShaderFormat Format : Formats)
	{
		FArray<FGpuShaderIR>& IRs = m_aIR[int(Format)];
		IRs.SetNum(m_nCombinations);
		for (int Combination = 0; Combination < m_nCombinations; Combination++)
		{
			FGpuShaderIR& rIR = IRs[Combination];
			rIR.m_Format = Format;
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	N/A
// ----------------------------------------------------------------
FReader& operator >> (FReader& rReader, FGpuShaderBinary& rBinary)
{
	rReader >> rBinary.m_Name;
	rReader >> rBinary.m_NameHash;
	rReader >> rBinary.m_nCombinations;
	rReader >> rBinary.m_aIR;
	return rReader;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rWriter, const FGpuShaderBinary& Binary)
{
	rWriter << Binary.m_Name;
	rWriter << Binary.m_NameHash;
	rWriter << Binary.m_nCombinations;
	rWriter << Binary.m_aIR;
	return rWriter;
}
