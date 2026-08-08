// ----------------------------------------------------------------
// File: gpu_sdl_shaderregistry.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_sdl_context.h"
#include "gpu_sdl_shaderregistry.h"

#ifdef F_WITH_SDL_SHADERCROSS
#include <SDL3_shadercross/SDL_shadercross.h>
#endif

// ----------------------------------------------------------------
// Function:	FGpuShaderRegistry_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_SDL::FGpuShaderRegistry_SDL(FGpuContext_SDL* pContext)
{
	m_pSDLDevice = pContext->GetSDLDevice();
}

// ----------------------------------------------------------------
// Function:	FGpuShaderRegistry_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_SDL::~FGpuShaderRegistry_SDL()
{
	UnloadShaders();
}

// ----------------------------------------------------------------
// Function:	StageShaderBinary
// Description:	N/A
// ----------------------------------------------------------------
void FGpuShaderRegistry_SDL::StageShaderBinary(FGpuShaderBinary&& Binary)
{
	F_CRITICAL_SECTION_SCOPE(m_StagedMutex);
	m_StagedBinaries.PushBack(FMove(Binary));
}

// ----------------------------------------------------------------
// Function:	CommitStagedShaderBinaries
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderRegistry_SDL::CommitStagedShaderBinaries()
{
	// Taken before loading, so a worker staging during the load is picked up by the next commit
	FArray<FGpuShaderBinary> Staged;
	{
		F_CRITICAL_SECTION_SCOPE(m_StagedMutex);
		FSwap(Staged, m_StagedBinaries);
	}

	return Staged.IsNonEmpty() && LoadShaders(Staged);
}

// ----------------------------------------------------------------
// Function:	LoadShaders
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderRegistry_SDL::LoadShaders(const FArray<FGpuShaderBinary>& Shaders)
{
#ifdef F_WITH_SDL_SHADERCROSS
	const bool bUseShaderCross = SDL_strcmp(SDL_GetGPUDeviceDriver(m_pSDLDevice), "vulkan") != 0;
#endif

	bool bReplacedAny = false;

	for (const FGpuShaderBinary& Shader : Shaders)
	{
		const FGpuShaderFormat Format = Shader.ContainsFormat(FGpuShaderFormat::SPIR_V_SDL) ? FGpuShaderFormat::SPIR_V_SDL : FGpuShaderFormat::SPIR_V;
		if (!Shader.ContainsFormat(Format))
			continue;

		for (int Combination = 0; Combination < Shader.GetNumCombinations(); Combination++)
		{
			const FGpuShaderIR& IR = Shader.GetIR(Format, Combination);
			const auto Key = Shader.GetUniqueKey(Combination);

			FGpuShader_SDL SDLShader;
			FGpuComputeShader_SDL ComputeShader;
			bool bHasGraphics = false;
			bool bHasCompute = false;
			bool bCreated = true;

			for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES && bCreated; iStage++)
			{
				const FGpuShaderStage Stage = FGpuShaderStage(iStage);
				if (!IR.ContainsStage(Stage))
					continue;

				const FArray<uint8>& ByteCode = IR.GetByteCode(Stage);
				const FGpuShaderReflection& Reflection = IR.GetStageReflection(Stage);

				switch (Stage)
				{
					case FGpuShaderStage::VERTEX:
					case FGpuShaderStage::FRAGMENT:
					{
						SDL_GPUShader* pSDLShader = nullptr;

	#ifdef F_WITH_SDL_SHADERCROSS
						if (bUseShaderCross)
						{
							SDL_ShaderCross_SPIRV_Info SpirvInfo{};
							SpirvInfo.bytecode = ByteCode.GetPtr();
							SpirvInfo.bytecode_size = ByteCode.GetNum();
							SpirvInfo.entrypoint = "main";
							SpirvInfo.shader_stage = Stage == FGpuShaderStage::VERTEX ? SDL_SHADERCROSS_SHADERSTAGE_VERTEX : SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT;

							SDL_ShaderCross_GraphicsShaderResourceInfo ResourceInfo{};
							ResourceInfo.num_samplers = Reflection.m_nSamplers;
							ResourceInfo.num_storage_textures = Reflection.m_nStorageTextures;
							ResourceInfo.num_storage_buffers = Reflection.m_nStorageBuffers;
							ResourceInfo.num_uniform_buffers = Reflection.m_nUniformBuffers;

							pSDLShader = SDL_ShaderCross_CompileGraphicsShaderFromSPIRV(m_pSDLDevice, &SpirvInfo, &ResourceInfo, 0);
						}
						else
	#endif
						{
							SDL_GPUShaderCreateInfo ShaderInfo{};
							ShaderInfo.code_size = ByteCode.GetNum();
							ShaderInfo.code = ByteCode.GetPtr();
							ShaderInfo.entrypoint = "main";
							ShaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
							ShaderInfo.stage = Stage == FGpuShaderStage::VERTEX ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
							ShaderInfo.num_samplers = Reflection.m_nSamplers;
							ShaderInfo.num_storage_buffers = Reflection.m_nStorageBuffers;
							ShaderInfo.num_storage_textures = Reflection.m_nStorageTextures;
							ShaderInfo.num_uniform_buffers = Reflection.m_nUniformBuffers;

							pSDLShader = SDL_CreateGPUShader(m_pSDLDevice, &ShaderInfo);
						}

						if (pSDLShader == nullptr)
						{
							FLog::Error("[SDLGpuDrv] SDL_CreateGPUShader failed: shader='%s' combination=%d stage=%d error='%s'", Shader.GetName().GetPtr(), Combination, iStage, SDL_GetError());
							bCreated = false;
							break;
						}

						SDLShader.m_aStage[iStage] = pSDLShader;
						SDLShader.m_aStorageBufferCount[iStage] = Reflection.m_nStorageBuffers;
						SDLShader.m_aSamplerCount[iStage] = Reflection.m_nSamplers;
						bHasGraphics = true;
						break;
					}
					case FGpuShaderStage::COMPUTE:
					{
						ComputeShader.m_ByteCode = ByteCode;
						ComputeShader.m_Reflection.m_nSamplers = Reflection.m_nSamplers;
						ComputeShader.m_Reflection.m_nStorageTextures = Reflection.m_nStorageTextures;
						ComputeShader.m_Reflection.m_nStorageBuffers = Reflection.m_nStorageBuffers;
						ComputeShader.m_Reflection.m_nUniformBuffers = Reflection.m_nUniformBuffers;
						bHasCompute = true;
						break;
					}
				}
			}

			// Release the shaders this key managed to create and move on, the batch is per key
			if (!bCreated)
			{
				SDLShader.Release(m_pSDLDevice);
				continue;
			}

			// Both maps change together, so a key that swapped stage shape leaves nothing stale behind
			bool bReplaced = false;
			if (const auto Existing = m_Shaders.Find(Key); Existing.IsValid())
			{
				Existing->Release(m_pSDLDevice);
				m_Shaders.Remove(Existing);
				bReplaced = true;
			}
			bReplaced |= m_ComputeShaders.Remove(Key);

			if (bHasGraphics)
				m_Shaders[Key] = SDLShader;
			if (bHasCompute)
				m_ComputeShaders[Key] = ComputeShader;

			if (bReplaced)
				bReplacedAny = true;
		}
	}

	return bReplacedAny;
}

// ----------------------------------------------------------------
// Function:	UnloadShaders
// Description:	N/A
// ----------------------------------------------------------------
void FGpuShaderRegistry_SDL::UnloadShaders()
{
	for (auto It = m_Shaders.GetIterator(); It.IsValid(); ++It)
	{
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
		{
			if (It->m_aStage[iStage] != nullptr)
				SDL_ReleaseGPUShader(m_pSDLDevice, It->m_aStage[iStage]);
		}
	}

	m_Shaders.Clear();
	m_ComputeShaders.Clear();
}

// ----------------------------------------------------------------
// Function:	GetShader
// Description:	N/A
// ----------------------------------------------------------------
const FGpuShader_SDL* FGpuShaderRegistry_SDL::GetShader(uint32 NameHash, uint32 Combination) const
{
	const auto Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto It = m_Shaders.Find(Key);

	if (It.IsValid())
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetComputeShader
// Description:	Returns stored compute shader bytecode and reflection
// ----------------------------------------------------------------
const FGpuComputeShader_SDL* FGpuShaderRegistry_SDL::GetComputeShader(uint32 NameHash, uint32 Combination) const
{
	const auto Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto It = m_ComputeShaders.Find(Key);

	if (It.IsValid())
		return &*It;

	return nullptr;
}
