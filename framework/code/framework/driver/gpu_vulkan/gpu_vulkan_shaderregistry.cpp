// ----------------------------------------------------------------
// File: gpu_vulkan_shaderregistry.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "gpu_vulkan_shaderregistry.h"
#include "gpu_vulkan_context.h"

// ----------------------------------------------------------------
// Function:	FGpuShaderRegistry_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_Vulkan::FGpuShaderRegistry_Vulkan(FGpuContext_Vulkan* pContext)
	: m_Device(pContext->GetDevice())
{
}

// ----------------------------------------------------------------
// Function:	~FGpuShaderRegistry_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuShaderRegistry_Vulkan::~FGpuShaderRegistry_Vulkan()
{
	UnloadShaders();
}

// ----------------------------------------------------------------
// Function:	StageShaderBinary
// Description:	Stage a binary for the next commit, no driver call happens here
// ----------------------------------------------------------------
void FGpuShaderRegistry_Vulkan::StageShaderBinary(FGpuShaderBinary&& Binary)
{
	F_CRITICAL_SECTION_SCOPE(m_StagedMutex);
	m_StagedBinaries.PushBack(FMove(Binary));
}

// ----------------------------------------------------------------
// Function:	CommitStagedShaderBinaries
// Description:	Hand the staged binaries to the driver in one batch
// ----------------------------------------------------------------
bool FGpuShaderRegistry_Vulkan::CommitStagedShaderBinaries()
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
// Description:	Compile SPIR-V bytecode into VkShaderModules for all stages
// ----------------------------------------------------------------
bool FGpuShaderRegistry_Vulkan::LoadShaders(const FArray<FGpuShaderBinary>& Shaders)
{
	bool bReplacedAny = false;

	for (const FGpuShaderBinary& ShaderBinary : Shaders)
	{
		if (!ShaderBinary.ContainsFormat(FGpuShaderFormat::SPIR_V))
			continue;

		for (int Combination = 0; Combination < ShaderBinary.GetNumCombinations(); Combination++)
		{
			const FGpuShaderIR& ShaderIR = ShaderBinary.GetIR(FGpuShaderFormat::SPIR_V, Combination);
			const uint64 Key = ShaderBinary.GetUniqueKey(Combination);

			FGpuShader_Vulkan VulkanShader;
			FGpuComputeShader_Vulkan ComputeShader;
			bool bHasGraphics = false;
			bool bHasCompute = false;
			bool bCreated = true;

			for (int iStage = 0; iStage < F_GPU_MAX_SHADER_STAGES && bCreated; iStage++)
			{
				const FGpuShaderStage Stage = FGpuShaderStage(iStage);
				if (!ShaderIR.ContainsStage(Stage))
					continue;

				const FArray<uint8>& ByteCode = ShaderIR.GetByteCode(Stage);
				const FGpuShaderReflection& Reflection = ShaderIR.GetStageReflection(Stage);

				switch (Stage)
				{
					case FGpuShaderStage::VERTEX:
					case FGpuShaderStage::FRAGMENT:
					{
						VkShaderModuleCreateInfo ModuleInfo{};
						ModuleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
						ModuleInfo.codeSize = ByteCode.GetNum();
						ModuleInfo.pCode = reinterpret_cast<const uint32*>(ByteCode.GetPtr());

						VkShaderModule ShaderModule = VK_NULL_HANDLE;
						if (vkCreateShaderModule(m_Device, &ModuleInfo, nullptr, &ShaderModule) != VK_SUCCESS)
						{
							FLog::Error("[VulkanDrv] vkCreateShaderModule failed: shader='%s' combination=%d stage=%d", ShaderBinary.GetName().GetPtr(), Combination, iStage);
							bCreated = false;
							break;
						}

						VulkanShader.m_aModule[iStage] = ShaderModule;
						VulkanShader.m_aSamplerCount[iStage] = Reflection.m_nSamplers;
						VulkanShader.m_aStorageBufferCount[iStage] = Reflection.m_nStorageBuffers;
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
						ComputeShader.m_Reflection.m_LocalSizeX = Reflection.m_LocalSizeX;
						ComputeShader.m_Reflection.m_LocalSizeY = Reflection.m_LocalSizeY;
						ComputeShader.m_Reflection.m_LocalSizeZ = Reflection.m_LocalSizeZ;
						bHasCompute = true;
						break;
					}
				}
			}

			// Release the modules this key managed to create and move on, the batch is per key
			if (!bCreated)
			{
				VulkanShader.Release(m_Device);
				continue;
			}

			// Both maps change together, so a key that swapped stage shape leaves nothing stale behind
			bool bReplaced = false;
			if (const auto ExistingEntry = m_Shaders.Find(Key); ExistingEntry.IsValid())
			{
				ExistingEntry->Release(m_Device);
				m_Shaders.Remove(ExistingEntry);
				bReplaced = true;
			}
			bReplaced |= m_ComputeShaders.Remove(Key);

			if (bHasGraphics)
				m_Shaders[Key] = VulkanShader;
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
// Description:	Release all VkShaderModules
// ----------------------------------------------------------------
void FGpuShaderRegistry_Vulkan::UnloadShaders()
{
	for (auto Iterator = m_Shaders.GetIterator(); Iterator.IsValid(); ++Iterator)
		Iterator->Release(m_Device);

	m_Shaders.Clear();
	m_ComputeShaders.Clear();
}

// ----------------------------------------------------------------
// Function:	GetShader
// Description:	Returns the shader entry for the given key
// ----------------------------------------------------------------
const FGpuShader_Vulkan* FGpuShaderRegistry_Vulkan::GetShader(uint32 NameHash, uint32 Combination) const
{
	const uint64 Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto Iterator = m_Shaders.Find(Key);

	if (Iterator.IsValid())
		return &*Iterator;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetComputeShader
// Description:	Returns the compute shader entry for the given key
// ----------------------------------------------------------------
const FGpuComputeShader_Vulkan* FGpuShaderRegistry_Vulkan::GetComputeShader(uint32 NameHash, uint32 Combination) const
{
	const uint64 Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto Iterator = m_ComputeShaders.Find(Key);

	if (Iterator.IsValid())
		return &*Iterator;

	return nullptr;
}
