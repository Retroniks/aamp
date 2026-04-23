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
// Function:	LoadShaders
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderRegistry_SDL::LoadShaders(const FArray<FGpuShaderBinary>& Shaders)
{
#ifdef F_WITH_SDL_SHADERCROSS
	const bool bUseShaderCross = SDL_strcmp(SDL_GetGPUDeviceDriver(m_pSDLDevice), "vulkan") != 0;
#endif

	for (const FGpuShaderBinary& Shader : Shaders)
	{
		if (!Shader.ContainsFormat(FGpuShaderFormat::SPIR_V))
			continue;

		for (int Combination = 0; Combination < Shader.GetNumCombinations(); Combination++)
		{
			const FGpuShaderIR& IR = Shader.GetIR(FGpuShaderFormat::SPIR_V, Combination);
			const auto Key = Shader.GetUniqueKey(Combination);

			if (const auto Existing = m_Shaders.Find(Key); Existing.IsValid())
			{
				Existing->Release(m_pSDLDevice);
				m_Shaders.Remove(Existing);
			}

			FGpuShader_SDL SDLShader;

			for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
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
							FLog::Error("[SDLGpuDrv] SDL_CreateGPUShader failed: '%s'", SDL_GetError());
							return false;
						}

						SDLShader.m_aStage[iStage] = pSDLShader;
						SDLShader.m_aStorageBufferCount[iStage] = Reflection.m_nStorageBuffers;
						SDLShader.m_aSamplerCount[iStage] = Reflection.m_nSamplers;
						break;
					}
					case FGpuShaderStage::COMPUTE:
					{
						FGpuComputeShader_SDL& rComputeShader = m_ComputeShaders[Key];
						rComputeShader.m_ByteCode = ByteCode;
						rComputeShader.m_Reflection.m_nSamplers = Reflection.m_nSamplers;
						rComputeShader.m_Reflection.m_nStorageTextures = Reflection.m_nStorageTextures;
						rComputeShader.m_Reflection.m_nStorageBuffers = Reflection.m_nStorageBuffers;
						rComputeShader.m_Reflection.m_nUniformBuffers = Reflection.m_nUniformBuffers;
						break;
					}
				}
			}

			m_Shaders[Key] = SDLShader;
		}
	}

	return true;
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

