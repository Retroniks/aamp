// ----------------------------------------------------------------
// File: gpu_sdl_shaderregistry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/hash/hash.h>
#include <framework/graphics/gpu/gpu_shader.h>

// ----------------------------------------------------------------
// Struct:		FGpuShader_SDL
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuShader_SDL
{
	void Release(SDL_GPUDevice* pDevice)
	{
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
		{
			SDL_ReleaseGPUShader(pDevice, m_aStage[iStage]);
			m_aStage[iStage] = nullptr;
		}
	}

	SDL_GPUShader* m_aStage[F_GPU_MAX_SHADER_STAGES] = {};
	uint32 m_aReadOnlyStorageBufferCount[F_GPU_MAX_SHADER_STAGES] = {};
	uint32 m_aSamplerMask[F_GPU_MAX_SHADER_STAGES] = {};
	uint32 m_aUniformBufferMask[F_GPU_MAX_SHADER_STAGES] = {};
};

// ----------------------------------------------------------------
// Struct:		FGpuComputeShader_SDL
// Description:	N/A
// ----------------------------------------------------------------
struct FGpuComputeShader_SDL
{
	FArray<uint8> m_ByteCode;
	FGpuShaderReflection m_Reflection;
};

// ----------------------------------------------------------------
// Class:		FGpuShaderRegistry_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderRegistry_SDL
{
public:
	FGpuShaderRegistry_SDL(class FGpuContext_SDL *pContext);
	~FGpuShaderRegistry_SDL();

	void StageShaderBinary(FGpuShaderBinary&& Binary);
	bool CommitStagedShaderBinaries();
	void UnloadShaders();

	const FGpuShader_SDL* GetShader(uint32 NameHash, uint32 Combination) const;
	const FGpuComputeShader_SDL* GetComputeShader(uint32 NameHash, uint32 Combination) const;

private:
	bool LoadShaders(const FArray<FGpuShaderBinary>&);

private:
	SDL_GPUDevice* m_pSDLDevice = nullptr;
	FFlatMap<uint64, FGpuShader_SDL> m_Shaders;
	FFlatMap<uint64, FGpuComputeShader_SDL> m_ComputeShaders;
	FArray<FGpuShaderBinary> m_StagedBinaries;
	FMutex m_StagedMutex;
};
