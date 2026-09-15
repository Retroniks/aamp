// ----------------------------------------------------------------
// File: gpu_vulkan_pipeline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/io/serialize.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_pipeline_util.h>
#include "gpu_vulkan_pipeline.h"
#include "gpu_vulkan_context.h"
#include "gpu_vulkan_translation.h"

static constexpr uint32 F_VULKAN_PIPELINE_CACHE_TAG = F_FOURCC('V', 'K', 'P', 'C');
static constexpr int F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE = 32;
static_assert(F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE % 4 == 0);

// ----------------------------------------------------------------
// Function:	WriteIdentityRecord
// Description:	Describe the device and driver the payload was produced on
// ----------------------------------------------------------------
static void WriteIdentityRecord(uint8* pRecord, VkPhysicalDevice PhysicalDevice)
{
	VkPhysicalDeviceProperties Properties{};
	vkGetPhysicalDeviceProperties(PhysicalDevice, &Properties);

	FMemoryWriter Writer;
	Writer << F_VULKAN_PIPELINE_CACHE_TAG;
	Writer << Properties.vendorID;
	Writer << Properties.deviceID;
	Writer << Properties.driverVersion;
	Writer.Write(Properties.pipelineCacheUUID, VK_UUID_SIZE);

	F_ASSERT(Writer.GetSize() == F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE);
	FMemory::Copy(pRecord, Writer.GetPtr(), F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE);
}

// ----------------------------------------------------------------
// Function:	IsIdentityRecordCurrent
// Description:	Returns true when the payload was produced on this device by this driver
// ----------------------------------------------------------------
static bool IsIdentityRecordCurrent(const FArray<uint8>& Data, VkPhysicalDevice PhysicalDevice)
{
	if (Data.GetNum() <= F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE)
		return false;

	uint8 aExpected[F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE];
	WriteIdentityRecord(aExpected, PhysicalDevice);

	// The tag is checked on its own, so the log tells a foreign payload apart from a device or driver change
	if (FMemory::Compare(Data.GetPtr(), aExpected, sizeof(F_VULKAN_PIPELINE_CACHE_TAG)) != 0)
	{
		FLog::Warning("[VulkanDrv] The pipeline cache payload is not a Vulkan payload, rebuilding it");
		return false;
	}

	if (FMemory::Compare(Data.GetPtr(), aExpected, F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE) != 0)
	{
		FLog::Warning("[VulkanDrv] The pipeline cache payload was produced on another device or driver, rebuilding it");
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	~FGpuPipelineCache_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineCache_Vulkan::~FGpuPipelineCache_Vulkan()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	Create all shared descriptor set layouts and pipeline layouts
// ----------------------------------------------------------------
void FGpuPipelineCache_Vulkan::Create(VkDevice Device, VkPhysicalDevice PhysicalDevice)
{
	m_Device = Device;
	m_PhysicalDevice = PhysicalDevice;

	// Created empty and valid from here on, since pipelines can be built before ImportData sees a persisted one
	{
		VkPipelineCacheCreateInfo CacheInfo{};
		CacheInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;

		if (vkCreatePipelineCache(m_Device, &CacheInfo, nullptr, &m_VulkanPipelineCache) != VK_SUCCESS)
			FLog::Warning("[VulkanDrv] vkCreatePipelineCache failed, pipelines will not share compilation work");
	}

	// Create sampler set layout (COMBINED_IMAGE_SAMPLER bindings 0..F_GPU_MAX_TEXTURE_BINDINGS-1)
	{
		VkDescriptorSetLayoutBinding aSamplerBindings[F_GPU_MAX_TEXTURE_BINDINGS];
		for (int iBinding = 0; iBinding < F_GPU_MAX_TEXTURE_BINDINGS; iBinding++)
		{
			aSamplerBindings[iBinding].binding = iBinding;
			aSamplerBindings[iBinding].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			aSamplerBindings[iBinding].descriptorCount = 1;
			aSamplerBindings[iBinding].stageFlags = VK_SHADER_STAGE_ALL;
			aSamplerBindings[iBinding].pImmutableSamplers = nullptr;
		}

		VkDescriptorSetLayoutCreateInfo SamplerLayoutInfo{};
		SamplerLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		SamplerLayoutInfo.bindingCount = F_GPU_MAX_TEXTURE_BINDINGS;
		SamplerLayoutInfo.pBindings = aSamplerBindings;

		vkCreateDescriptorSetLayout(m_Device, &SamplerLayoutInfo, nullptr, &m_SamplerSetLayout);
	}

	// Create UBO set layout (UNIFORM_BUFFER bindings 0..F_GPU_MAX_CONSTANT_BINDINGS-1)
	{
		VkDescriptorSetLayoutBinding aUBOBindings[F_GPU_MAX_CONSTANT_BINDINGS];
		for (int iBinding = 0; iBinding < F_GPU_MAX_CONSTANT_BINDINGS; iBinding++)
		{
			aUBOBindings[iBinding].binding = iBinding;
			aUBOBindings[iBinding].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			aUBOBindings[iBinding].descriptorCount = 1;
			aUBOBindings[iBinding].stageFlags = VK_SHADER_STAGE_ALL;
			aUBOBindings[iBinding].pImmutableSamplers = nullptr;
		}

		VkDescriptorSetLayoutCreateInfo UBOLayoutInfo{};
		UBOLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		UBOLayoutInfo.bindingCount = F_GPU_MAX_CONSTANT_BINDINGS;
		UBOLayoutInfo.pBindings = aUBOBindings;

		vkCreateDescriptorSetLayout(m_Device, &UBOLayoutInfo, nullptr, &m_UBOSetLayout);
	}

	// Create storage buffer set layout (STORAGE_BUFFER bindings 0..F_GPU_MAX_STORAGE_BINDINGS-1)
	{
		VkDescriptorSetLayoutBinding aStorageBindings[F_GPU_MAX_STORAGE_BINDINGS];
		for (int iBinding = 0; iBinding < F_GPU_MAX_STORAGE_BINDINGS; iBinding++)
		{
			aStorageBindings[iBinding].binding = iBinding;
			aStorageBindings[iBinding].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			aStorageBindings[iBinding].descriptorCount = 1;
			aStorageBindings[iBinding].stageFlags = VK_SHADER_STAGE_ALL;
			aStorageBindings[iBinding].pImmutableSamplers = nullptr;
		}

		VkDescriptorSetLayoutCreateInfo StorageLayoutInfo{};
		StorageLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		StorageLayoutInfo.bindingCount = F_GPU_MAX_STORAGE_BINDINGS;
		StorageLayoutInfo.pBindings = aStorageBindings;

		vkCreateDescriptorSetLayout(m_Device, &StorageLayoutInfo, nullptr, &m_StorageSetLayout);
	}

	// Create storage image set layout (STORAGE_IMAGE bindings 0..F_GPU_MAX_TEXTURE_BINDINGS-1)
	{
		VkDescriptorSetLayoutBinding aStorageImageBindings[F_GPU_MAX_TEXTURE_BINDINGS];
		for (int iBinding = 0; iBinding < F_GPU_MAX_TEXTURE_BINDINGS; iBinding++)
		{
			aStorageImageBindings[iBinding].binding = iBinding;
			aStorageImageBindings[iBinding].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			aStorageImageBindings[iBinding].descriptorCount = 1;
			aStorageImageBindings[iBinding].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
			aStorageImageBindings[iBinding].pImmutableSamplers = nullptr;
		}

		VkDescriptorSetLayoutCreateInfo StorageImageLayoutInfo{};
		StorageImageLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		StorageImageLayoutInfo.bindingCount = F_GPU_MAX_TEXTURE_BINDINGS;
		StorageImageLayoutInfo.pBindings = aStorageImageBindings;

		vkCreateDescriptorSetLayout(m_Device, &StorageImageLayoutInfo, nullptr, &m_StorageImageSetLayout);
	}

	// Create graphics pipeline layout
	{
		const VkDescriptorSetLayout aGraphicsSets[] = {
			m_SamplerSetLayout,
			m_UBOSetLayout,
			m_SamplerSetLayout,
			m_UBOSetLayout,
			m_StorageSetLayout
		};

		VkPipelineLayoutCreateInfo GraphicsLayoutInfo{};
		GraphicsLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		GraphicsLayoutInfo.setLayoutCount = 5;
		GraphicsLayoutInfo.pSetLayouts = aGraphicsSets;

		vkCreatePipelineLayout(m_Device, &GraphicsLayoutInfo, nullptr, &m_GraphicsPipelineLayout);
	}

	// Create compute pipeline layout
	{
		const VkDescriptorSetLayout aComputeSets[] = {
			m_SamplerSetLayout,
			m_StorageSetLayout,
			m_UBOSetLayout,
			m_StorageSetLayout,
			m_StorageImageSetLayout
		};

		VkPipelineLayoutCreateInfo ComputeLayoutInfo{};
		ComputeLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		ComputeLayoutInfo.setLayoutCount = 5;
		ComputeLayoutInfo.pSetLayouts = aComputeSets;

		vkCreatePipelineLayout(m_Device, &ComputeLayoutInfo, nullptr, &m_ComputePipelineLayout);
	}
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	Destroy all pipelines and layouts
// ----------------------------------------------------------------
void FGpuPipelineCache_Vulkan::Destroy()
{
	ClearPipelines();

	// Deliberately not released by ClearPipelines, so a shader reload keeps the driver's compilation work
	if (m_VulkanPipelineCache != VK_NULL_HANDLE)
	{
		vkDestroyPipelineCache(m_Device, m_VulkanPipelineCache, nullptr);
		m_VulkanPipelineCache = VK_NULL_HANDLE;
	}

	if (m_GraphicsPipelineLayout != VK_NULL_HANDLE)
	{
		vkDestroyPipelineLayout(m_Device, m_GraphicsPipelineLayout, nullptr);
		m_GraphicsPipelineLayout = VK_NULL_HANDLE;
	}
	if (m_ComputePipelineLayout != VK_NULL_HANDLE)
	{
		vkDestroyPipelineLayout(m_Device, m_ComputePipelineLayout, nullptr);
		m_ComputePipelineLayout = VK_NULL_HANDLE;
	}
	if (m_SamplerSetLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(m_Device, m_SamplerSetLayout, nullptr);
		m_SamplerSetLayout = VK_NULL_HANDLE;
	}
	if (m_UBOSetLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(m_Device, m_UBOSetLayout, nullptr);
		m_UBOSetLayout = VK_NULL_HANDLE;
	}
	if (m_StorageSetLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(m_Device, m_StorageSetLayout, nullptr);
		m_StorageSetLayout = VK_NULL_HANDLE;
	}

	if (m_StorageImageSetLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(m_Device, m_StorageImageSetLayout, nullptr);
		m_StorageImageSetLayout = VK_NULL_HANDLE;
	}

	m_PhysicalDevice = VK_NULL_HANDLE;
	m_Device = VK_NULL_HANDLE;
}

// ----------------------------------------------------------------
// Function:	ClearPipelines
// Description:	Release the cached pipelines only, the layouts and device stay usable
// ----------------------------------------------------------------
void FGpuPipelineCache_Vulkan::ClearPipelines()
{
	for (auto Iterator = m_Pipelines.GetIterator(); Iterator.IsValid(); ++Iterator)
	{
		if (*Iterator != VK_NULL_HANDLE)
			vkDestroyPipeline(m_Device, *Iterator, nullptr);
	}

	m_Pipelines.Clear();
}

// ----------------------------------------------------------------
// Function:	GetOrCreate
// Description:	Build pipeline key from attrib and geometry, then look up or build
// ----------------------------------------------------------------
VkPipeline FGpuPipelineCache_Vulkan::GetOrCreate(const FGpuGraphicsAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_Vulkan* pShader, const VkFormat* pColorFormats, int nColorFormats, VkFormat DepthFormat)
{
	int aColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	for (int iFormat = 0; iFormat < nColorFormats; iFormat++)
		aColorFormats[iFormat] = int(pColorFormats[iFormat]);

	const FGpuPipelineDesc Desc(*pAttrib, *pGeometry, aColorFormats, nColorFormats, int(DepthFormat));
	return GetOrCreate(Desc, pShader);
}

// ----------------------------------------------------------------
// Function:	GetOrCreate (from FGpuPipelineDesc)
// Description:	N/A
// ----------------------------------------------------------------
VkPipeline FGpuPipelineCache_Vulkan::GetOrCreate(const FGpuPipelineDesc& Desc, const FGpuShader_Vulkan* pShader)
{
	const FGpuPipelineKey Key(Desc);
	const auto ExistingEntry = m_Pipelines.Find(Key);
	if (ExistingEntry.IsValid())
		return *ExistingEntry;

	VkPipeline Pipeline = BuildPipeline(Desc, pShader);
	if (Pipeline != VK_NULL_HANDLE)
		m_Pipelines[Key] = Pipeline;

	return Pipeline;
}

// ----------------------------------------------------------------
// Function:	ImportData
// Description:	Merge a persisted payload into the live Vulkan pipeline cache
// ----------------------------------------------------------------
bool FGpuPipelineCache_Vulkan::ImportData(const FArray<uint8>& Data)
{
	if (m_VulkanPipelineCache == VK_NULL_HANDLE)
		return false;

	// Nothing rejected here ever reaches the driver, which is the point of the record
	if (!IsIdentityRecordCurrent(Data, m_PhysicalDevice))
		return false;

	// The live cache keeps its handle, so the payload goes into a temporary that is merged into it
	VkPipelineCacheCreateInfo CacheInfo{};
	CacheInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
	CacheInfo.initialDataSize = Data.GetNum() - F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE;
	CacheInfo.pInitialData = Data.GetPtr() + F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE;

	VkPipelineCache TempCache = VK_NULL_HANDLE;
	if (vkCreatePipelineCache(m_Device, &CacheInfo, nullptr, &TempCache) != VK_SUCCESS)
	{
		FLog::Warning("[VulkanDrv] The persisted pipeline cache payload was rejected by the driver");
		return false;
	}

	const VkResult MergeResult = vkMergePipelineCaches(m_Device, m_VulkanPipelineCache, 1, &TempCache);
	vkDestroyPipelineCache(m_Device, TempCache, nullptr);

	if (MergeResult != VK_SUCCESS)
	{
		FLog::Warning("[VulkanDrv] vkMergePipelineCaches failed");
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ExportData
// Description:	Write the identity record followed by the Vulkan pipeline cache contents
// ----------------------------------------------------------------
void FGpuPipelineCache_Vulkan::ExportData(FArray<uint8>& rData) const
{
	rData.Clear();

	if (m_VulkanPipelineCache == VK_NULL_HANDLE)
		return;

	size_t nBytes = 0;
	if (vkGetPipelineCacheData(m_Device, m_VulkanPipelineCache, &nBytes, nullptr) != VK_SUCCESS || nBytes == 0)
		return;

	rData.SetNum(F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE + int(nBytes));
	WriteIdentityRecord(rData.GetPtr(), m_PhysicalDevice);

	if (vkGetPipelineCacheData(m_Device, m_VulkanPipelineCache, &nBytes, rData.GetPtr() + F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE) != VK_SUCCESS)
	{
		rData.Clear();
		return;
	}

	// The second call can report fewer bytes than the first, so the array is trimmed to what was written
	rData.SetNum(F_VULKAN_PIPELINE_CACHE_IDENTITY_SIZE + int(nBytes));
}

// ----------------------------------------------------------------
// Function:	BuildPipeline
// Description:	Compile a new VkPipeline from FGpuPipelineDesc using dynamic rendering
// ----------------------------------------------------------------
VkPipeline FGpuPipelineCache_Vulkan::BuildPipeline(const FGpuPipelineDesc& Desc, const FGpuShader_Vulkan* pShader)
{
	// Vertex input attributes
	VkVertexInputAttributeDescription aAttributes[F_GPU_MAX_VERTEX_ATTRIBS]{};
	int nVertexAttribs = 0;
	for (int iAttrib = 0; iAttrib < F_GPU_MAX_VERTEX_ATTRIBS; iAttrib++)
	{
		const FGpuGeometry::LVertexAttrib& VertexAttrib = Desc.m_VertexAttribs[iAttrib];
		if (!VertexAttrib.m_bDeclared)
			continue;

		aAttributes[nVertexAttribs].location = iAttrib;
		aAttributes[nVertexAttribs].binding = 0;
		aAttributes[nVertexAttribs].format = FGpuTranslation_Vulkan::ToVertexFormat(FGpuDataType(VertexAttrib.m_DataType), VertexAttrib.m_nComponents, bool(VertexAttrib.m_bNormalize));
		aAttributes[nVertexAttribs].offset = VertexAttrib.m_Offset;
		nVertexAttribs++;
	}

	VkVertexInputBindingDescription BindingDescription{};
	BindingDescription.binding = 0;
	BindingDescription.stride = Desc.m_Stride;
	BindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	VkPipelineVertexInputStateCreateInfo VertexInputInfo{};
	VertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	VertexInputInfo.vertexBindingDescriptionCount = 1;
	VertexInputInfo.pVertexBindingDescriptions = &BindingDescription;
	VertexInputInfo.vertexAttributeDescriptionCount = nVertexAttribs;
	VertexInputInfo.pVertexAttributeDescriptions = aAttributes;

	// Input assembly
	VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo{};
	InputAssemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	InputAssemblyInfo.topology = FGpuTranslation_Vulkan::ToPrimitive(Desc.m_Primitive);
	InputAssemblyInfo.primitiveRestartEnable = VK_FALSE;

	// Viewport and scissor (dynamic)
	VkPipelineViewportStateCreateInfo ViewportInfo{};
	ViewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	ViewportInfo.viewportCount = 1;
	ViewportInfo.scissorCount = 1;

	// Rasterizer
	VkPipelineRasterizationStateCreateInfo RasterizerInfo{};
	RasterizerInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	RasterizerInfo.polygonMode = Desc.m_RasterMode == F_GPU_RASTERMODE_WIRE ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
	RasterizerInfo.lineWidth = 1.0f;
	RasterizerInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	RasterizerInfo.depthBiasEnable = Desc.m_DepthOffset != 0 ? VK_TRUE : VK_FALSE;
	RasterizerInfo.depthBiasSlopeFactor = float32(Desc.m_DepthOffset >> 8);
	RasterizerInfo.depthBiasConstantFactor = float32(Desc.m_DepthOffset & 0xFF);
	RasterizerInfo.depthBiasClamp = 0.0f;

	switch (FGpuCullMode(Desc.m_FaceCull))
	{
		case F_GPU_CULL_NONE:
			RasterizerInfo.cullMode = VK_CULL_MODE_NONE;
			break;
		case F_GPU_CULL_BACK:
			RasterizerInfo.cullMode = VK_CULL_MODE_BACK_BIT;
			break;
		case F_GPU_CULL_FRONT:
			RasterizerInfo.cullMode = VK_CULL_MODE_FRONT_BIT;
			break;
	}

	// Multisampling (off)
	VkPipelineMultisampleStateCreateInfo MultisampleInfo{};
	MultisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	MultisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	// Depth/stencil
	const bool bHasDepth = Desc.m_DepthFormat != int(VK_FORMAT_UNDEFINED);
	VkPipelineDepthStencilStateCreateInfo DepthStencilInfo{};
	DepthStencilInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;

	if (bHasDepth)
	{
		DepthStencilInfo.depthTestEnable = Desc.m_ZTest != F_GPU_TEST_ALWAYS ? VK_TRUE : VK_FALSE;
		DepthStencilInfo.depthWriteEnable = Desc.m_bWriteZ ? VK_TRUE : VK_FALSE;
		DepthStencilInfo.depthCompareOp = FGpuTranslation_Vulkan::ToCompareOp(Desc.m_ZTest);

		if (Desc.m_bStencil)
		{
			DepthStencilInfo.stencilTestEnable = VK_TRUE;
			DepthStencilInfo.front.failOp = FGpuTranslation_Vulkan::ToStencilOp(Desc.m_StencilOpFront & 0xF);
			DepthStencilInfo.front.depthFailOp = FGpuTranslation_Vulkan::ToStencilOp((Desc.m_StencilOpFront >> 4) & 0xF);
			DepthStencilInfo.front.passOp = FGpuTranslation_Vulkan::ToStencilOp((Desc.m_StencilOpFront >> 8) & 0xF);
			DepthStencilInfo.front.compareOp = FGpuTranslation_Vulkan::ToCompareOp(Desc.m_StencilTestFront & 0xF);
			DepthStencilInfo.front.compareMask = uint8((Desc.m_StencilTestFront >> 12) & 0xFF);
			DepthStencilInfo.front.writeMask = uint8(Desc.m_StencilMask);
			DepthStencilInfo.back.failOp = FGpuTranslation_Vulkan::ToStencilOp(Desc.m_StencilOpBack & 0xF);
			DepthStencilInfo.back.depthFailOp = FGpuTranslation_Vulkan::ToStencilOp((Desc.m_StencilOpBack >> 4) & 0xF);
			DepthStencilInfo.back.passOp = FGpuTranslation_Vulkan::ToStencilOp((Desc.m_StencilOpBack >> 8) & 0xF);
			DepthStencilInfo.back.compareOp = FGpuTranslation_Vulkan::ToCompareOp(Desc.m_StencilTestBack & 0xF);
			DepthStencilInfo.back.compareMask = DepthStencilInfo.front.compareMask;
			DepthStencilInfo.back.writeMask = DepthStencilInfo.front.writeMask;
		}
	}

	// Color blend attachments
	const uint8 ColorWriteMask = Desc.m_bWriteColor
		? VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
		: 0;
	VkPipelineColorBlendAttachmentState aColorBlendAttachments[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	const int nColorTargets = int(Desc.m_nColorAttachments);
	for (int iTarget = 0; iTarget < nColorTargets; iTarget++)
	{
		aColorBlendAttachments[iTarget] = FGpuTranslation_Vulkan::ToBlendState(FGpuBlendMode(Desc.m_BlendMode));
		aColorBlendAttachments[iTarget].colorWriteMask = ColorWriteMask;
	}

	VkPipelineColorBlendStateCreateInfo ColorBlendInfo{};
	ColorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	ColorBlendInfo.attachmentCount = nColorTargets;
	ColorBlendInfo.pAttachments = aColorBlendAttachments;

	// Dynamic state (viewport, scissor, stencil ref)
	const VkDynamicState aDynamicStates[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
		VK_DYNAMIC_STATE_STENCIL_REFERENCE
	};

	VkPipelineDynamicStateCreateInfo DynamicStateInfo{};
	DynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	DynamicStateInfo.dynamicStateCount = 3;
	DynamicStateInfo.pDynamicStates = aDynamicStates;

	// Shader stages
	VkPipelineShaderStageCreateInfo aStages[2]{};
	aStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	aStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	aStages[0].module = pShader->m_aModule[int(FGpuShaderStage::VERTEX)];
	aStages[0].pName = "main";
	aStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	aStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	aStages[1].module = pShader->m_aModule[int(FGpuShaderStage::FRAGMENT)];
	aStages[1].pName = "main";

	// Dynamic rendering color formats
	VkFormat aColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	for (int iFormat = 0; iFormat < nColorTargets; iFormat++)
		aColorFormats[iFormat] = VkFormat(Desc.m_aColorFormats[iFormat]);

	// Dynamic rendering attachments via VkPipelineRenderingCreateInfo
	VkPipelineRenderingCreateInfo RenderingInfo{};
	RenderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	RenderingInfo.colorAttachmentCount = nColorTargets;
	RenderingInfo.pColorAttachmentFormats = aColorFormats;
	RenderingInfo.depthAttachmentFormat = bHasDepth ? VkFormat(Desc.m_DepthFormat) : VK_FORMAT_UNDEFINED;

	// Stencil format: depth format if it includes stencil
	const VkFormat DepthFmt = VkFormat(Desc.m_DepthFormat);
	if (DepthFmt == VK_FORMAT_D24_UNORM_S8_UINT || DepthFmt == VK_FORMAT_D32_SFLOAT_S8_UINT)
		RenderingInfo.stencilAttachmentFormat = DepthFmt;

	VkGraphicsPipelineCreateInfo PipelineInfo{};
	PipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	PipelineInfo.pNext = &RenderingInfo;
	PipelineInfo.stageCount = 2;
	PipelineInfo.pStages = aStages;
	PipelineInfo.pVertexInputState = &VertexInputInfo;
	PipelineInfo.pInputAssemblyState = &InputAssemblyInfo;
	PipelineInfo.pViewportState = &ViewportInfo;
	PipelineInfo.pRasterizationState = &RasterizerInfo;
	PipelineInfo.pMultisampleState = &MultisampleInfo;
	PipelineInfo.pDepthStencilState = &DepthStencilInfo;
	PipelineInfo.pColorBlendState = &ColorBlendInfo;
	PipelineInfo.pDynamicState = &DynamicStateInfo;
	PipelineInfo.layout = m_GraphicsPipelineLayout;
	PipelineInfo.renderPass = VK_NULL_HANDLE;

	VkPipeline Pipeline = VK_NULL_HANDLE;
	if (vkCreateGraphicsPipelines(m_Device, m_VulkanPipelineCache, 1, &PipelineInfo, nullptr, &Pipeline) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateGraphicsPipelines failed");
		return VK_NULL_HANDLE;
	}

	return Pipeline;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	~FGpuComputePipelineCache_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuComputePipelineCache_Vulkan::~FGpuComputePipelineCache_Vulkan()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputePipelineCache_Vulkan::Create(VkDevice Device, const FGpuPipelineCache_Vulkan* pPipelineCache)
{
	m_Device = Device;
	m_pPipelineCache = pPipelineCache;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputePipelineCache_Vulkan::Destroy()
{
	ClearPipelines();

	m_pPipelineCache = nullptr;
	m_Device = VK_NULL_HANDLE;
}

// ----------------------------------------------------------------
// Function:	ClearPipelines
// Description:	Release the cached pipelines only, the device stays usable
// ----------------------------------------------------------------
void FGpuComputePipelineCache_Vulkan::ClearPipelines()
{
	for (auto Iterator = m_Pipelines.GetIterator(); Iterator.IsValid(); ++Iterator)
	{
		if (*Iterator != VK_NULL_HANDLE)
			vkDestroyPipeline(m_Device, *Iterator, nullptr);
	}

	m_Pipelines.Clear();
}

// ----------------------------------------------------------------
// Function:	GetOrCreate
// Description:	Look up or build a compute pipeline for the specified shader
// ----------------------------------------------------------------
VkPipeline FGpuComputePipelineCache_Vulkan::GetOrCreate(uint32 NameHash, uint32 Combination, const FGpuShaderRegistry_Vulkan& Registry)
{
	const uint64 Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto ExistingEntry = m_Pipelines.Find(Key);
	if (ExistingEntry.IsValid())
		return *ExistingEntry;

	const FGpuComputeShader_Vulkan* pShaderData = Registry.GetComputeShader(NameHash, Combination);
	if (pShaderData == nullptr)
		return VK_NULL_HANDLE;

	VkShaderModuleCreateInfo ModuleInfo{};
	ModuleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	ModuleInfo.codeSize = pShaderData->m_ByteCode.GetNum();
	ModuleInfo.pCode = reinterpret_cast<const uint32*>(pShaderData->m_ByteCode.GetPtr());

	VkShaderModule ComputeModule = VK_NULL_HANDLE;
	if (vkCreateShaderModule(m_Device, &ModuleInfo, nullptr, &ComputeModule) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] Compute vkCreateShaderModule failed");
		return VK_NULL_HANDLE;
	}

	VkComputePipelineCreateInfo ComputePipelineInfo{};
	ComputePipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
	ComputePipelineInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	ComputePipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
	ComputePipelineInfo.stage.module = ComputeModule;
	ComputePipelineInfo.stage.pName = "main";
	ComputePipelineInfo.layout = m_pPipelineCache->GetComputePipelineLayout();

	VkPipeline Pipeline = VK_NULL_HANDLE;
	const VkResult CreateResult = vkCreateComputePipelines(m_Device, m_pPipelineCache->GetVulkanPipelineCache(), 1, &ComputePipelineInfo, nullptr, &Pipeline);

	vkDestroyShaderModule(m_Device, ComputeModule, nullptr);

	if (CreateResult != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateComputePipelines failed");
		return VK_NULL_HANDLE;
	}

	m_Pipelines[Key] = Pipeline;
	return Pipeline;
}
