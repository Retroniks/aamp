// ----------------------------------------------------------------
// File: gpu_vulkan_shaderregistry.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <vulkan/vulkan.h>
#include <framework/base/container/flatmap.h>
#include <framework/graphics/gpu/gpu_shader.h>

class FGpuContext_Vulkan;

// ----------------------------------------------------------------
// Struct:		FGpuShader_Vulkan
// Description:	Stores stage specific VkShaderModule handles
// ----------------------------------------------------------------
struct FGpuShader_Vulkan
{
	void Release(VkDevice Device)
	{
		for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES; iStage++)
		{
			if (m_aModule[iStage] != VK_NULL_HANDLE)
			{
				vkDestroyShaderModule(Device, m_aModule[iStage], nullptr);
				m_aModule[iStage] = VK_NULL_HANDLE;
			}
		}
	}

	VkShaderModule m_aModule[F_GPU_MAX_SHADER_STAGES] = { VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE };
	uint32 m_aSamplerCount[F_GPU_MAX_SHADER_STAGES] = {};
	uint32 m_aStorageBufferCount[F_GPU_MAX_SHADER_STAGES] = {};
};

// ----------------------------------------------------------------
// Struct:		FGpuComputeShader_Vulkan
// Description:	Stores compute shader bytecode and reflection for lazy pipeline creation
// ----------------------------------------------------------------
struct FGpuComputeShader_Vulkan
{
	FArray<uint8> m_ByteCode;
	FGpuShaderReflection m_Reflection;
};

// ----------------------------------------------------------------
// Class:		FGpuShaderRegistry_Vulkan
// Description:	Manages VkShaderModules for all loaded shader binaries
// ----------------------------------------------------------------
class FGpuShaderRegistry_Vulkan
{
public:
	FGpuShaderRegistry_Vulkan(FGpuContext_Vulkan* pContext);
	~FGpuShaderRegistry_Vulkan();

	// Compile SPIR-V bytecode into VkShaderModules
	bool LoadShaders(const FArray<FGpuShaderBinary>& Shaders);
	// Release all loaded shader modules
	void UnloadShaders();

	// Returns the shader entry for the given name hash and combination
	const FGpuShader_Vulkan* GetShader(uint32 NameHash, uint32 Combination) const;
	// Returns the compute shader entry for the given name hash and combination
	const FGpuComputeShader_Vulkan* GetComputeShader(uint32 NameHash, uint32 Combination) const;

private:
	FFlatMap<uint64, FGpuShader_Vulkan> m_Shaders;
	FFlatMap<uint64, FGpuComputeShader_Vulkan> m_ComputeShaders;
	VkDevice m_Device = VK_NULL_HANDLE;
};
