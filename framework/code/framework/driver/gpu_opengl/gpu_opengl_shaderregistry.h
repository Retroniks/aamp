// ----------------------------------------------------------------
// File: gpu_opengl_shaderregistry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/flatmap.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/graphics/gpu/gpu_shader.h>

// ----------------------------------------------------------------
// Class:		FGpuShaderRegistry_OpenGL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderRegistry_OpenGL
{
public:
	FGpuShaderRegistry_OpenGL(FGpuContext*, const FString& Version);
	~FGpuShaderRegistry_OpenGL();

	void StageShaderBinary(FGpuShaderBinary&& Binary);
	bool CommitStagedShaderBinaries();
	void UnloadShaders();

	GLuint GetShader(uint32 NameHash, uint32 Combination);

private:
	bool LoadShaders(const FArray<FGpuShaderBinary>&);
	GLuint CompileCombination(const FGpuShaderBinary&, uint32 Combination);

private:
	FString m_Version;
	FGpuShaderFormat m_Format = FGpuShaderFormat::OPENGL3;
	FFlatMap<uint64, GLuint> m_Shaders;
	FArray<FGpuShaderBinary> m_StagedBinaries;
	FMutex m_StagedMutex;
	bool m_bSupportsHardwarePCF = false;
	bool m_bSupportsComputeShader = false;
	int m_nMaxStorageBufferBindings = 0;
};
