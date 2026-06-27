// ----------------------------------------------------------------
// File: gpu_opengl_shaderregistry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/flatmap.h>

// ----------------------------------------------------------------
// Class:		FGpuShaderRegistry_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderRegistry_OpenGL
{
public:
	FGpuShaderRegistry_OpenGL(FGpuContext*, const FString& Version);
	~FGpuShaderRegistry_OpenGL();

	bool LoadShaders(const FArray<FGpuShaderBinary>&);
	void UnloadShaders();

	GLuint GetShader(uint32 NameHash, uint32 Combination);

private:
	GLuint CompileCombination(const FGpuShaderBinary&, uint32 Combination);

private:
	FString m_Version;
	FFlatMap<uint64, GLuint> m_Shaders;
	bool m_bSupportsHardwarePCF = false;
	bool m_bSupportsComputeShader = false;
};
