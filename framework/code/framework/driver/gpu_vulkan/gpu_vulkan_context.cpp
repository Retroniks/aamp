// ----------------------------------------------------------------
// File: gpu_vulkan_context.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL_vulkan.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/cpu/numericlimits.h>
#include <framework/base/hash/hash.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/system/system.h>
#include <framework/driver/app_sdl/window_sdl.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/gpu/gpu_pipelinecache.h>
#include <framework/graphics/gpu/gpu_resourcemanager.h>
#include "gpu_vulkan_context.h"
#include "gpu_vulkan_buffer.h"
#include "gpu_vulkan_fence.h"
#include "gpu_vulkan_sampler.h"
#include "gpu_vulkan_texture.h"
#include "gpu_vulkan_transfer.h"

F_CLASS_REGISTER_EX(FGpuContext_Vulkan, "VulkanDrv");

// ----------------------------------------------------------------
// Function:	IsInstanceLayerAvailable
// Description:	Returns true when the loader can provide the named instance layer
// ----------------------------------------------------------------
static bool IsInstanceLayerAvailable(const char* pLayerName)
{
	uint32 nLayers = 0;
	const VkResult CountResult = vkEnumerateInstanceLayerProperties(&nLayers, nullptr);
	if ((CountResult != VK_SUCCESS && CountResult != VK_INCOMPLETE) || nLayers == 0)
		return false;

	FArray<VkLayerProperties> Layers;
	Layers.SetNum(int(nLayers));
	if (vkEnumerateInstanceLayerProperties(&nLayers, Layers.GetPtr()) != VK_SUCCESS)
		return false;

	for (const VkLayerProperties& Layer : Layers)
	{
		if (FStringTools::Compare(Layer.layerName, pLayerName) == 0)
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	IsInstanceExtensionAvailable
// Description:	Returns true when the named instance extension is available, from the named layer if given
// ----------------------------------------------------------------
static bool IsInstanceExtensionAvailable(const char* pExtensionName, const char* pLayerName = nullptr)
{
	uint32 nExtensions = 0;
	const VkResult CountResult = vkEnumerateInstanceExtensionProperties(pLayerName, &nExtensions, nullptr);
	if ((CountResult != VK_SUCCESS && CountResult != VK_INCOMPLETE) || nExtensions == 0)
		return false;

	FArray<VkExtensionProperties> Extensions;
	Extensions.SetNum(nExtensions);
	if (vkEnumerateInstanceExtensionProperties(pLayerName, &nExtensions, Extensions.GetPtr()) != VK_SUCCESS)
		return false;

	for (const VkExtensionProperties& Extension : Extensions)
	{
		if (FStringTools::Compare(Extension.extensionName, pExtensionName) == 0)
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	DebugMessengerCallback
// Description:	Forward Vulkan validation messages to the log
// ----------------------------------------------------------------
static VKAPI_ATTR VkBool32 VKAPI_CALL DebugMessengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT Severity, VkDebugUtilsMessageTypeFlagsEXT /*MessageType*/, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* /*pUserData*/)
{
	if (Severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
		FLog::Error("[VulkanDrv] %s", pCallbackData->pMessage);
	else if (Severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
		FLog::Warning("[VulkanDrv] %s", pCallbackData->pMessage);

	return VK_FALSE;
}

// ----------------------------------------------------------------
// Function:	InsertMemoryBarrier
// Description:	Translate framework barrier flags to a Vulkan synchronization2 memory barrier
// ----------------------------------------------------------------
static void InsertMemoryBarrier(VkCommandBuffer CommandBuffer, uint32 BarrierFlags, VkPipelineStageFlags2 SourceStages, VkAccessFlags2 SourceAccess)
{
	if (BarrierFlags == F_GPU_BARRIER_NONE)
		return;

	VkPipelineStageFlags2 DestinationStages = VK_PIPELINE_STAGE_2_NONE;
	VkAccessFlags2 DestinationAccess = VK_ACCESS_2_NONE;
	const VkPipelineStageFlags2 ShaderStages = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
	if (BarrierFlags & F_GPU_BARRIER_STORAGE)
	{
		DestinationStages |= ShaderStages;
		DestinationAccess |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
	}
	if (BarrierFlags & F_GPU_BARRIER_SAMPLED_IMAGE)
	{
		DestinationStages |= ShaderStages;
		DestinationAccess |= VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
	}
	if (BarrierFlags & F_GPU_BARRIER_STORAGE_IMAGE)
	{
		DestinationStages |= ShaderStages;
		DestinationAccess |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
	}
	if (BarrierFlags & F_GPU_BARRIER_UNIFORM)
	{
		DestinationStages |= ShaderStages;
		DestinationAccess |= VK_ACCESS_2_UNIFORM_READ_BIT;
	}
	if (BarrierFlags & F_GPU_BARRIER_INDIRECT)
	{
		DestinationStages |= VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
		DestinationAccess |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
	}
	if (BarrierFlags & F_GPU_BARRIER_FRAMEBUFFER)
	{
		DestinationStages |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
		DestinationAccess |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	}

	if (DestinationStages == VK_PIPELINE_STAGE_2_NONE)
		return;

	VkMemoryBarrier2 Barrier{};
	Barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
	Barrier.srcStageMask = SourceStages;
	Barrier.srcAccessMask = SourceAccess;
	Barrier.dstStageMask = DestinationStages;
	Barrier.dstAccessMask = DestinationAccess;

	VkDependencyInfo DependencyInfo{};
	DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	DependencyInfo.memoryBarrierCount = 1;
	DependencyInfo.pMemoryBarriers = &Barrier;
	vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
}

// ----------------------------------------------------------------
// Function:	CollectGeometryBarrierFlags
// Description:	Collect pre-draw barriers from a command range and nested chains
// ----------------------------------------------------------------
static uint32 CollectGeometryBarrierFlags(const FGpuCommand* const* ppCommands, int nCommands)
{
	uint32 BarrierFlags = F_GPU_BARRIER_NONE;
	for (int iCommand = 0; iCommand < nCommands; iCommand++)
	{
		const FGpuCommand* pCommand = ppCommands[iCommand];
		if (pCommand->m_Type == F_GPU_COMMAND_RENDER_GEOMETRY)
			BarrierFlags |= static_cast<const FGpuCommand_Geometry*>(pCommand)->m_BarrierFlags;
		else if (pCommand->m_Type == F_GPU_COMMAND_CHAIN)
		{
			const FGpuCommand_Chain* pChain = static_cast<const FGpuCommand_Chain*>(pCommand);
			BarrierFlags |= CollectGeometryBarrierFlags(pChain->m_ppCommands, pChain->m_nCommands);
		}
	}

	return BarrierFlags;
}

// ----------------------------------------------------------------
// Function:	CollectRenderBarrierFlags
// Description:	Collect pre-draw barriers until the matching end-render command
// ----------------------------------------------------------------
static uint32 CollectRenderBarrierFlags(const FGpuCommand* const* ppCommands, int nCommands, int iBeginRender)
{
	uint32 BarrierFlags = F_GPU_BARRIER_NONE;
	for (int iCommand = iBeginRender + 1; iCommand < nCommands; iCommand++)
	{
		const FGpuCommand* pCommand = ppCommands[iCommand];
		if (pCommand->m_Type == F_GPU_COMMAND_END_RENDER || pCommand->m_Type == F_GPU_COMMAND_BEGIN_RENDER)
			break;
		if (pCommand->m_Type == F_GPU_COMMAND_RENDER_GEOMETRY)
			BarrierFlags |= static_cast<const FGpuCommand_Geometry*>(pCommand)->m_BarrierFlags;
		else if (pCommand->m_Type == F_GPU_COMMAND_CHAIN)
		{
			const FGpuCommand_Chain* pChain = static_cast<const FGpuCommand_Chain*>(pCommand);
			BarrierFlags |= CollectGeometryBarrierFlags(pChain->m_ppCommands, pChain->m_nCommands);
		}
	}

	return BarrierFlags;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FGpuContext_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuContext_Vulkan::FGpuContext_Vulkan() = default;

// ----------------------------------------------------------------
// Function:	~FGpuContext_Vulkan
// Description:	N/A
// ----------------------------------------------------------------
FGpuContext_Vulkan::~FGpuContext_Vulkan() = default;

// ----------------------------------------------------------------
// Function:	Create
// Description:	Create instance, device, swapchain and all driver subsystems
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::Create(FWindow* pWindow, const FGpuContextDesc& Info)
{
	F_ASSERT(m_ResourceManager == nullptr);
	m_ResourceManager.Reset(new FGpuResourceManager(this, F_VULKAN_RESOURCE_MANAGER_CONFIG));

	m_SwapchainDesc.m_Size = pWindow->GetDrawableSize();
	m_SwapchainDesc.m_SwapInterval = Info.m_SwapInterval;

	if (!CreateInstance(Info.m_ApplicationName, Info.m_ValidationLevel))
		return false;

	SDL_Window* pSDLWindow = FSafeCast<FWindow_SDL>(pWindow)->GetSDLWindow();
	if (!CreateSurface(pSDLWindow))
		return false;

	if (!SelectPhysicalDevice(Info.m_bFavorDiscreteGPU))
		return false;

	if (!CreateDevice())
		return false;

	m_MemoryAllocator.Create(m_Device, m_PhysicalDevice);

	if (!CreateSwapchain())
		return false;

	m_nDescriptorPoolDraws = uint32(FMax(Info.m_nExpectedDrawsPerFrame, 1));
	if (!CreateFrameData())
		return false;

	// Create timeline semaphore
	{
		VkSemaphoreTypeCreateInfo SemaphoreTypeInfo{};
		SemaphoreTypeInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
		SemaphoreTypeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		SemaphoreTypeInfo.initialValue = 0;

		VkSemaphoreCreateInfo SemaphoreInfo{};
		SemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		SemaphoreInfo.pNext = &SemaphoreTypeInfo;

		if (vkCreateSemaphore(m_Device, &SemaphoreInfo, nullptr, &m_TimelineSemaphore) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create timeline semaphore");
			return false;
		}
	}

	m_ShaderRegistry.Reset(new FGpuShaderRegistry_Vulkan(this));
	m_PipelineCache.Create(m_Device, m_PhysicalDevice);
	m_ComputePipelineCache.Create(m_Device, &m_PipelineCache);
	m_TransferManager.Reset(new FGpuTransferManager_Vulkan(this));

	// Fill in capabilities
	m_Capabilities.m_bSupportsStorageBuffer = true;
	m_Capabilities.m_bSupportsComputeShader = true;
	m_Capabilities.m_bSupportsHardwarePCF = true;
	m_Capabilities.m_AlignmentIndexBuffer = sizeof(uint32);
	m_Capabilities.m_AlignmentConstantBuffer = int(m_MinUniformBufferOffsetAlignment);

	// Clip space: Vulkan NDC Z is [0, 1], same as SDL Vulkan backend
	m_Transforms.m_NativeClipSpaceTransform = mat4::ConstructIdentity();
	m_Transforms.m_NativeClipSpaceTransform.SetRow(2, vec4(0.0f, 0.0f, 0.5f, 0.5f));
	m_Transforms.m_ShadowBiasTransform = mat4::ConstructTranslation(vec3(0.5f, 0.5f, 0.5f));
	m_Transforms.m_ShadowBiasTransform.Scale(vec3(0.5f, -0.5f, 0.5f));

	// Store API names
	m_Info.m_DisplayName = FStringFormat("Vulkan %u.%u", VK_API_VERSION_MAJOR(F_VULKAN_API_VERSION), VK_API_VERSION_MINOR(F_VULKAN_API_VERSION));
	m_Info.m_ShortName = "Vulkan";

	// Log info
	FLog::Info("[VulkanDrv] Initialized %s", m_Info.m_DisplayName.GetPtr());

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateInstance
// Description:	Create VkInstance with SDL extensions and optional validation and synchronization validation
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::CreateInstance(const FString& ApplicationName, int ValidationLevel)
{
	// SDL Vulkan instance extensions
	uint32 nSDLExtensions = 0;
	const char* const* ppSDLExtensions = SDL_Vulkan_GetInstanceExtensions(&nSDLExtensions);
	if (ppSDLExtensions == nullptr)
	{
		FLog::Error("[VulkanDrv] SDL_Vulkan_GetInstanceExtensions failed: %s", SDL_GetError());
		return false;
	}

	// Checked rather than assumed, a missing layer would otherwise fail vkCreateInstance and the whole context
	const char* pValidationLayers[] = { "VK_LAYER_KHRONOS_validation" };
	const bool bValidationLayer = ValidationLevel > 0 && IsInstanceLayerAvailable(pValidationLayers[0]);
	const bool bDebugUtils = ValidationLevel > 0 && IsInstanceExtensionAvailable(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	const bool bLayerSettings = bValidationLayer && ValidationLevel > 1 && IsInstanceExtensionAvailable(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME, pValidationLayers[0]);
	const uint32 nValidationLayers = bValidationLayer ? 1 : 0;

	if (ValidationLevel > 0 && !bValidationLayer)
		FLog::Warning("[VulkanDrv] %s is not present, continuing without GPU validation", pValidationLayers[0]);
	if (ValidationLevel > 0 && !bDebugUtils)
		FLog::Warning("[VulkanDrv] %s is not present, validation messages will not reach the log", VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	if (bValidationLayer && ValidationLevel > 1 && !bLayerSettings)
		FLog::Warning("[VulkanDrv] %s is not present, continuing without synchronization validation", VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);

	FArray<const char*> InstanceExtensions;
	for (uint32 i = 0; i < nSDLExtensions; i++)
		InstanceExtensions.PushBack(ppSDLExtensions[i]);
	if (bDebugUtils)
		InstanceExtensions.PushBack(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	if (bLayerSettings)
		InstanceExtensions.PushBack(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);

	// Declared out here so it can be chained into instance creation and then reused for the messenger itself
	VkDebugUtilsMessengerCreateInfoEXT DebugInfo{};
	if (bDebugUtils)
	{
		DebugInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		DebugInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
		DebugInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
		DebugInfo.pfnUserCallback = DebugMessengerCallback;
	}

	// Synchronization validation is off by default in the validation layer
	const VkBool32 SyncValidation = VK_TRUE;
	VkLayerSettingEXT SyncValidationSetting{};
	SyncValidationSetting.pLayerName = pValidationLayers[0];
	SyncValidationSetting.pSettingName = "validate_sync";
	SyncValidationSetting.type = VK_LAYER_SETTING_TYPE_BOOL32_EXT;
	SyncValidationSetting.valueCount = 1;
	SyncValidationSetting.pValues = &SyncValidation;

	VkLayerSettingsCreateInfoEXT LayerSettingsInfo{};
	LayerSettingsInfo.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
	LayerSettingsInfo.pNext = bDebugUtils ? &DebugInfo : nullptr;
	LayerSettingsInfo.settingCount = 1;
	LayerSettingsInfo.pSettings = &SyncValidationSetting;

	VkApplicationInfo AppInfo{};
	AppInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	AppInfo.pApplicationName = ApplicationName.GetPtr();
	AppInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
	AppInfo.apiVersion = F_VULKAN_API_VERSION;

	VkInstanceCreateInfo InstanceInfo{};
	InstanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	InstanceInfo.pApplicationInfo = &AppInfo;
	InstanceInfo.enabledExtensionCount = InstanceExtensions.GetNum();
	InstanceInfo.ppEnabledExtensionNames = InstanceExtensions.GetPtr();
	InstanceInfo.enabledLayerCount = nValidationLayers;
	InstanceInfo.ppEnabledLayerNames = nValidationLayers > 0 ? pValidationLayers : nullptr;
	InstanceInfo.pNext = bLayerSettings ? &LayerSettingsInfo : LayerSettingsInfo.pNext;

	const VkResult CreateResult = vkCreateInstance(&InstanceInfo, nullptr, &m_Instance);
	if (CreateResult != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateInstance failed (%d)", int(CreateResult));
		return false;
	}

	// Messenger chained into VkInstanceCreateInfo only lives for that call, this one lasts the whole run
	if (bDebugUtils)
	{
		auto CreateDebugMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_Instance, "vkCreateDebugUtilsMessengerEXT"));
		if (CreateDebugMessenger == nullptr || CreateDebugMessenger(m_Instance, &DebugInfo, nullptr, &m_DebugMessenger) != VK_SUCCESS)
			FLog::Warning("[VulkanDrv] vkCreateDebugUtilsMessengerEXT failed, validation messages will not reach the log");
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	SelectPhysicalDevice
// Description:	Pick the best available physical device
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::SelectPhysicalDevice(bool bFavorDiscreteGPU)
{
	uint32 nDevices = 0;
	vkEnumeratePhysicalDevices(m_Instance, &nDevices, nullptr);
	if (nDevices == 0)
	{
		FLog::Error("[VulkanDrv] No Vulkan physical devices found");
		return false;
	}

	FArray<VkPhysicalDevice> PhysicalDevices;
	PhysicalDevices.SetNum(nDevices);
	vkEnumeratePhysicalDevices(m_Instance, &nDevices, PhysicalDevices.GetPtr());

	const VkPhysicalDeviceType PreferredDeviceType = bFavorDiscreteGPU ? VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU : VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;

	// Prefer the requested device type and fall back to the first device with a supported version
	for (int iDevice = 0; iDevice < PhysicalDevices.GetNum(); iDevice++)
	{
		VkPhysicalDeviceProperties Properties{};
		vkGetPhysicalDeviceProperties(PhysicalDevices[iDevice], &Properties);

		// Instance creation accepts devices older than the requested version
		if (Properties.apiVersion < F_VULKAN_API_VERSION)
			continue;

		if (m_PhysicalDevice == VK_NULL_HANDLE)
			m_PhysicalDevice = PhysicalDevices[iDevice];

		if (Properties.deviceType == PreferredDeviceType)
		{
			m_PhysicalDevice = PhysicalDevices[iDevice];
			break;
		}
	}

	if (m_PhysicalDevice == VK_NULL_HANDLE)
	{
		FLog::Error("[VulkanDrv] No device supports Vulkan %u.%u", VK_API_VERSION_MAJOR(F_VULKAN_API_VERSION), VK_API_VERSION_MINOR(F_VULKAN_API_VERSION));
		return false;
	}

	// Read limits
	VkPhysicalDeviceProperties DeviceProperties{};
	vkGetPhysicalDeviceProperties(m_PhysicalDevice, &DeviceProperties);
	m_MinUniformBufferOffsetAlignment = DeviceProperties.limits.minUniformBufferOffsetAlignment;

	// Find graphics queue family that supports present
	uint32 nQueueFamilies = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &nQueueFamilies, nullptr);
	FArray<VkQueueFamilyProperties> QueueFamilies;
	QueueFamilies.SetNum(nQueueFamilies);
	vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &nQueueFamilies, QueueFamilies.GetPtr());

	m_GraphicsQueueFamily = UINT32_MAX;
	for (uint32 iFamily = 0; iFamily < nQueueFamilies; iFamily++)
	{
		if (!(QueueFamilies[iFamily].queueFlags & VK_QUEUE_GRAPHICS_BIT))
			continue;

		VkBool32 bSupportsPresent = VK_FALSE;
		vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, iFamily, m_Surface, &bSupportsPresent);
		if (bSupportsPresent)
		{
			m_GraphicsQueueFamily = iFamily;
			break;
		}
	}

	if (m_GraphicsQueueFamily == UINT32_MAX)
	{
		FLog::Error("[VulkanDrv] No suitable graphics+present queue family found");
		return false;
	}

	// Prefer a dedicated transfer family. A second graphics-family queue still permits an independent submission when no dedicated family exists
	m_TransferQueueFamily = m_GraphicsQueueFamily;
	m_iTransferQueue = 0;
	for (uint32 iFamily = 0; iFamily < nQueueFamilies; iFamily++)
	{
		const VkQueueFlags QueueFlags = QueueFamilies[iFamily].queueFlags;
		if ((QueueFlags & VK_QUEUE_TRANSFER_BIT) && !(QueueFlags & VK_QUEUE_GRAPHICS_BIT))
		{
			m_TransferQueueFamily = iFamily;
			break;
		}
	}
	if (m_TransferQueueFamily == m_GraphicsQueueFamily && QueueFamilies[m_GraphicsQueueFamily].queueCount > 1)
		m_iTransferQueue = 1;

	// Device info
	m_Info.m_DeviceName = DeviceProperties.deviceName;

	FLog::Info("[VulkanDrv] Physical device: %s", DeviceProperties.deviceName);
	FLog::Info("[VulkanDrv] Initial resource transfer queue: family=%u queue=%u", m_TransferQueueFamily, m_iTransferQueue);

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateDevice
// Description:	Create logical device with Vulkan 1.2/1.3 feature chains and push descriptor extension
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::CreateDevice()
{
	const char* apDeviceExtensions[] =
	{
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	};

	const float aQueuePriorities[] = { 1.0f, 1.0f };
	VkDeviceQueueCreateInfo aQueueInfos[2]{};
	int nQueueInfos = 1;
	aQueueInfos[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	aQueueInfos[0].queueFamilyIndex = m_GraphicsQueueFamily;
	aQueueInfos[0].queueCount = m_TransferQueueFamily == m_GraphicsQueueFamily && m_iTransferQueue > 0 ? 2 : 1;
	aQueueInfos[0].pQueuePriorities = aQueuePriorities;
	if (m_TransferQueueFamily != m_GraphicsQueueFamily)
	{
		aQueueInfos[1].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		aQueueInfos[1].queueFamilyIndex = m_TransferQueueFamily;
		aQueueInfos[1].queueCount = 1;
		aQueueInfos[1].pQueuePriorities = aQueuePriorities;
		nQueueInfos++;
	}

	// Enable the 1.2/1.3 features we use (core version structs, not extensions)
	VkPhysicalDeviceVulkan13Features Vk13Features{};
	Vk13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	Vk13Features.dynamicRendering = VK_TRUE;
	Vk13Features.synchronization2 = VK_TRUE;

	VkPhysicalDeviceVulkan12Features Vk12Features{};
	Vk12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
	Vk12Features.timelineSemaphore = VK_TRUE;
	Vk12Features.pNext = &Vk13Features;

	VkPhysicalDeviceFeatures2 Features2{};
	Features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	Features2.features.fillModeNonSolid = VK_TRUE;
	Features2.pNext = &Vk12Features;

	// Device-level layers are deprecated - only instance layers apply, so enabledLayerCount stays 0
	VkDeviceCreateInfo DeviceInfo{};
	DeviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	DeviceInfo.pNext = &Features2;
	DeviceInfo.queueCreateInfoCount = nQueueInfos;
	DeviceInfo.pQueueCreateInfos = aQueueInfos;
	DeviceInfo.enabledExtensionCount = 1;
	DeviceInfo.ppEnabledExtensionNames = apDeviceExtensions;

	if (vkCreateDevice(m_PhysicalDevice, &DeviceInfo, nullptr, &m_Device) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkCreateDevice failed");
		return false;
	}

	vkGetDeviceQueue(m_Device, m_GraphicsQueueFamily, 0, &m_GraphicsQueue);
	vkGetDeviceQueue(m_Device, m_TransferQueueFamily, m_iTransferQueue, &m_TransferQueue);

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateSurface
// Description:	Create a VkSurfaceKHR from the SDL window
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::CreateSurface(SDL_Window* pSDLWindow)
{
	m_pSDLWindow = pSDLWindow;

	if (!SDL_Vulkan_CreateSurface(pSDLWindow, m_Instance, nullptr, &m_Surface))
	{
		FLog::Error("[VulkanDrv] SDL_Vulkan_CreateSurface failed: %s", SDL_GetError());
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	RecreateSurface
// Description:	Destroy swapchain and recreate surface
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::RecreateSurface()
{
	F_ASSERT(m_pSDLWindow != nullptr);

	// Swapchain belongs to the lost surface and has to go before it
	DestroySwapchain();

	if (m_Surface != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
		m_Surface = VK_NULL_HANDLE;
	}

	if (!CreateSurface(m_pSDLWindow))
		return false;

	// Queue family was chosen for the old surface and has to present to the new one as well
	VkBool32 bSupportsPresent = VK_FALSE;
	const VkResult SupportResult = vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, m_GraphicsQueueFamily, m_Surface, &bSupportsPresent);
	if (SupportResult != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] vkGetPhysicalDeviceSurfaceSupportKHR failed (%d)", int(SupportResult));
		return false;
	}

	if (!bSupportsPresent)
	{
		FLog::Error("[VulkanDrv] Graphics queue family cannot present to the recreated surface");
		return false;
	}

	FLog::Info("[VulkanDrv] Recreated lost surface");

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateSwapchain
// Description:	Create VkSwapchainKHR and image views, replacing any existing swapchain
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::CreateSwapchain()
{
	VkSurfaceCapabilitiesKHR SurfaceCapabilities{};
	const VkResult CapabilitiesResult = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_PhysicalDevice, m_Surface, &SurfaceCapabilities);
	if (CapabilitiesResult != VK_SUCCESS)
	{
		m_bRecreateSurface |= CapabilitiesResult == VK_ERROR_SURFACE_LOST_KHR;
		FLog::Error("[VulkanDrv] vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed (%d)", int(CapabilitiesResult));
		return false;
	}

	// Choose extent, the surface either dictates it or leaves it to the app
	VkExtent2D Extent = SurfaceCapabilities.currentExtent;
	if (Extent.width == UINT32_MAX)
	{
		Extent.width = FClamp(uint32(m_SwapchainDesc.m_Size.x), SurfaceCapabilities.minImageExtent.width, SurfaceCapabilities.maxImageExtent.width);
		Extent.height = FClamp(uint32(m_SwapchainDesc.m_Size.y), SurfaceCapabilities.minImageExtent.height, SurfaceCapabilities.maxImageExtent.height);
	}

	// Minimized window has a zero extent and no swapchain until it is restored, checked before the other surface queries since this runs every frame while minimized
	if (Extent.width == 0 || Extent.height == 0)
	{
		m_SwapchainExtent = Extent;
		DestroySwapchain();
		return false;
	}

	// Choose image count
	uint32 ImageCount = SurfaceCapabilities.minImageCount + 1;
	if (SurfaceCapabilities.maxImageCount > 0 && ImageCount > SurfaceCapabilities.maxImageCount)
		ImageCount = SurfaceCapabilities.maxImageCount;

	// Choose format: prefer BGRA8 SRGB or fall back to first available
	uint32 nFormats = 0;
	const VkResult FormatCountResult = vkGetPhysicalDeviceSurfaceFormatsKHR(m_PhysicalDevice, m_Surface, &nFormats, nullptr);
	if (FormatCountResult != VK_SUCCESS || nFormats == 0 || nFormats > uint32(FNumericLimits<int>::GetMax()))
	{
		FLog::Error("[VulkanDrv] Failed to query swapchain surface format count (%d, %u formats)", int(FormatCountResult), nFormats);
		return false;
	}

	FArray<VkSurfaceFormatKHR> SurfaceFormats;
	SurfaceFormats.SetNum(int(nFormats));
	const VkResult FormatsResult = vkGetPhysicalDeviceSurfaceFormatsKHR(m_PhysicalDevice, m_Surface, &nFormats, SurfaceFormats.GetPtr());
	if (FormatsResult != VK_SUCCESS || nFormats == 0)
	{
		FLog::Error("[VulkanDrv] Failed to query swapchain surface formats (%d, %u formats)", int(FormatsResult), nFormats);
		return false;
	}

	VkSurfaceFormatKHR ChosenFormat = SurfaceFormats[0];
	for (uint32 iFormat = 0; iFormat < nFormats; iFormat++)
	{
		if (SurfaceFormats[iFormat].format == VK_FORMAT_B8G8R8A8_SRGB && SurfaceFormats[iFormat].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
		{
			ChosenFormat = SurfaceFormats[iFormat];
			break;
		}
	}

	if (ChosenFormat.format != VK_FORMAT_B8G8R8A8_SRGB)
	{
		for (uint32 iFormat = 0; iFormat < nFormats; iFormat++)
		{
			if (SurfaceFormats[iFormat].format == VK_FORMAT_R8G8B8A8_SRGB && SurfaceFormats[iFormat].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
			{
				ChosenFormat = SurfaceFormats[iFormat];
				break;
			}
		}
	}

	// Choose present mode
	VkPresentModeKHR ChosenPresentMode = VK_PRESENT_MODE_FIFO_KHR;
	FGpuSwapInterval FallbackSwapInterval = FGpuSwapInterval::VSYNC;
	const FGpuSwapInterval SwapInterval = m_SwapchainDesc.m_SwapInterval;
	if (SwapInterval == FGpuSwapInterval::IMMEDIATE || SwapInterval == FGpuSwapInterval::MAILBOX)
	{
		uint32 nPresentModes = 0;
		const VkPresentModeKHR Desired = SwapInterval == FGpuSwapInterval::MAILBOX ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR;
		if (vkGetPhysicalDeviceSurfacePresentModesKHR(m_PhysicalDevice, m_Surface, &nPresentModes, nullptr) == VK_SUCCESS && nPresentModes > 0 && nPresentModes <= uint32(FNumericLimits<int>::GetMax()))
		{
			FArray<VkPresentModeKHR> PresentModes;
			PresentModes.SetNum(nPresentModes);

			if (vkGetPhysicalDeviceSurfacePresentModesKHR(m_PhysicalDevice, m_Surface, &nPresentModes, PresentModes.GetPtr()) == VK_SUCCESS)
			{
				PresentModes.SetNum(nPresentModes);
				if (PresentModes.Find(Desired).IsValid())
					ChosenPresentMode = Desired;
			}
		}

		if (ChosenPresentMode != Desired)
			FallbackSwapInterval = SwapInterval;
	}

	// Fallback is reported once and not on every resize
	if (FallbackSwapInterval != FGpuSwapInterval::VSYNC && FallbackSwapInterval != m_FallbackSwapInterval)
		FLog::Warning("[VulkanDrv] Requested present mode not supported, falling back to VSYNC");
	m_FallbackSwapInterval = FallbackSwapInterval;

	VkSwapchainCreateInfoKHR SwapchainInfo{};
	SwapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	SwapchainInfo.surface = m_Surface;
	SwapchainInfo.minImageCount = ImageCount;
	SwapchainInfo.imageFormat = ChosenFormat.format;
	SwapchainInfo.imageColorSpace = ChosenFormat.colorSpace;
	SwapchainInfo.imageExtent = Extent;
	SwapchainInfo.imageArrayLayers = 1;
	SwapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	SwapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	SwapchainInfo.preTransform = SurfaceCapabilities.currentTransform;
	SwapchainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	SwapchainInfo.presentMode = ChosenPresentMode;
	SwapchainInfo.clipped = VK_TRUE;
	SwapchainInfo.oldSwapchain = m_Swapchain; // Handing over the old swapchain lets the driver reuse the old presentation resources, creation retires it even on failure

	VkSwapchainKHR NewSwapchain = VK_NULL_HANDLE;
	const VkResult CreateResult = vkCreateSwapchainKHR(m_Device, &SwapchainInfo, nullptr, &NewSwapchain);
	DestroySwapchain();

	if (CreateResult != VK_SUCCESS)
	{
		m_bRecreateSurface |= CreateResult == VK_ERROR_SURFACE_LOST_KHR;
		FLog::Error("[VulkanDrv] vkCreateSwapchainKHR failed (%d)", int(CreateResult));
		return false;
	}

	m_Swapchain = NewSwapchain;

	// Retrieve at most one image per render-complete semaphore.
	uint32 nImages = F_VULKAN_MAX_SWAPCHAIN_IMAGES;
	m_SwapchainImages.SetNum(int(nImages));
	const VkResult ImagesResult = vkGetSwapchainImagesKHR(m_Device, m_Swapchain, &nImages, m_SwapchainImages.GetPtr());
	if (ImagesResult != VK_SUCCESS || nImages == 0)
	{
		FLog::Error("[VulkanDrv] Failed to query swapchain images (%d, %u images)", int(ImagesResult), nImages);
		DestroySwapchain();
		return false;
	}

	m_SwapchainImages.SetNum(int(nImages));

	// Create image views
	m_SwapchainImageViews.SetNum(nImages);
	for (uint32 iImage = 0; iImage < nImages; iImage++)
	{
		VkImageViewCreateInfo ImageViewInfo{};
		ImageViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		ImageViewInfo.image = m_SwapchainImages[iImage];
		ImageViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		ImageViewInfo.format = ChosenFormat.format;
		ImageViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		ImageViewInfo.subresourceRange.baseMipLevel = 0;
		ImageViewInfo.subresourceRange.levelCount = 1;
		ImageViewInfo.subresourceRange.baseArrayLayer = 0;
		ImageViewInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(m_Device, &ImageViewInfo, nullptr, &m_SwapchainImageViews[iImage]) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create swapchain image view");
			m_SwapchainImageViews[iImage] = VK_NULL_HANDLE;
			DestroySwapchain();
			return false;
		}
	}

	// Create render complete semaphores for each swapchain image
	VkSemaphoreCreateInfo SemInfo{};
	SemInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	for (uint32 iImage = 0; iImage < nImages; iImage++)
	{
		if (vkCreateSemaphore(m_Device, &SemInfo, nullptr, &m_aRenderComplete[iImage]) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create render complete semaphore");
			m_aRenderComplete[iImage] = VK_NULL_HANDLE;
			DestroySwapchain();
			return false;
		}
	}

	m_SwapchainExtent = Extent;
	m_SwapchainFormat = ChosenFormat.format;
	m_Capabilities.m_bSwapchainSRGB = ChosenFormat.format == VK_FORMAT_B8G8R8A8_SRGB || ChosenFormat.format == VK_FORMAT_R8G8B8A8_SRGB;

	return true;
}

// ----------------------------------------------------------------
// Function:	DestroySwapchain
// Description:	Destroy swapchain and the swapchain image views
// ----------------------------------------------------------------
void FGpuContext_Vulkan::DestroySwapchain()
{
	for (int iView = 0; iView < m_SwapchainImageViews.GetNum(); iView++)
		vkDestroyImageView(m_Device, m_SwapchainImageViews[iView], nullptr);

	for (int iImage = 0; iImage < F_VULKAN_MAX_SWAPCHAIN_IMAGES; iImage++)
	{
		if (m_aRenderComplete[iImage] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(m_Device, m_aRenderComplete[iImage], nullptr);
			m_aRenderComplete[iImage] = VK_NULL_HANDLE;
		}
	}

	if (m_Swapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(m_Device, m_Swapchain, nullptr);
		m_Swapchain = VK_NULL_HANDLE;
	}

	m_SwapchainImageViews.Clear();
	m_SwapchainImages.Clear();
}

// ----------------------------------------------------------------
// Function:	AcquireSwapchainImage
// Description:	Acquire the next swapchain image and recreate the swapchain first when needed
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::AcquireSwapchainImage()
{
	const VkSemaphore ImageAvailable = m_aFrameData[m_FrameIndex].m_ImageAvailable;

	// Out of date swapchain is recreated and acquired once more before the frame goes without it
	for (int iAttempt = 0; iAttempt < 2; iAttempt++)
	{
		if (IsDeviceLost())
			return false;

		// Once this frame recorded a swapchain image the recreate waits for the next frame
		if ((m_bRecreateSurface || m_bRecreateSwapchain) && !m_bSwapchainUsedThisFrame)
		{
			vkDeviceWaitIdle(m_Device);

			// Lost surface is replaced first since the swapchain is created from it
			if (m_bRecreateSurface)
			{
				m_bRecreateSurface = !RecreateSurface();
				m_bRecreateSwapchain = true;
			}

			if (!m_bRecreateSurface)
				m_bRecreateSwapchain = !CreateSwapchain();
		}

		// A missing swapchain can be recreated on a later frame
		if (m_Swapchain == VK_NULL_HANDLE)
			return false;

		// Suboptimal still acquires the image and signals the semaphore, so the frame renders and the next one recreates
		const VkResult AcquireResult = vkAcquireNextImageKHR(m_Device, m_Swapchain, UINT64_MAX, ImageAvailable, VK_NULL_HANDLE, &m_CurrentSwapchainImageIndex);
		if (AcquireResult == VK_SUCCESS || AcquireResult == VK_SUBOPTIMAL_KHR)
		{
			m_bRecreateSwapchain |= AcquireResult == VK_SUBOPTIMAL_KHR;
			return true;
		}

		if (AcquireResult == VK_ERROR_DEVICE_LOST)
		{
			SetDeviceLost("vkAcquireNextImageKHR");
			return false;
		}

		m_bRecreateSwapchain = true;

		// Lost surface happens when the window moves to another display path, such as a remote desktop session ending
		if (AcquireResult == VK_ERROR_SURFACE_LOST_KHR)
		{
			FLog::Warning("[VulkanDrv] Surface lost on acquire, recreating");
			m_bRecreateSurface = true;
			continue;
		}

		if (AcquireResult != VK_ERROR_OUT_OF_DATE_KHR)
		{
			FLog::Error("[VulkanDrv] vkAcquireNextImageKHR failed (%d)", int(AcquireResult));
			return false;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	CreateFrameData
// Description:	Create frame local command pools, uniform buffers and semaphores
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::CreateFrameData()
{
	for (int iFrame = 0; iFrame < F_VULKAN_FRAMES_IN_FLIGHT; iFrame++)
	{
		LFrameData& rFrameData = m_aFrameData[iFrame];

		// Command pool
		VkCommandPoolCreateInfo PoolInfo{};
		PoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		PoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		PoolInfo.queueFamilyIndex = m_GraphicsQueueFamily;
		if (vkCreateCommandPool(m_Device, &PoolInfo, nullptr, &rFrameData.m_CommandPool) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create command pool");
			return false;
		}

		// Command buffer
		VkCommandBufferAllocateInfo AllocInfo{};
		AllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		AllocInfo.commandPool = rFrameData.m_CommandPool;
		AllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		AllocInfo.commandBufferCount = 1;
		if (vkAllocateCommandBuffers(m_Device, &AllocInfo, &rFrameData.m_CommandBuffer) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to allocate command buffer");
			return false;
		}

		// Uniform buffer
		VkBufferCreateInfo UniformBufferInfo{};
		UniformBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		UniformBufferInfo.size = F_VULKAN_UNIFORM_BUFFER_SIZE;
		UniformBufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		UniformBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		if (vkCreateBuffer(m_Device, &UniformBufferInfo, nullptr, &rFrameData.m_UniformBuffer) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create uniform buffer");
			return false;
		}

		VkMemoryRequirements UniformMemoryRequirements{};
		vkGetBufferMemoryRequirements(m_Device, rFrameData.m_UniformBuffer, &UniformMemoryRequirements);

		const VkMemoryPropertyFlags HostMemoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		if (!m_MemoryAllocator.Allocate(UniformMemoryRequirements, HostMemoryFlags, rFrameData.m_UniformAllocation))
		{
			FLog::Error("[VulkanDrv] Failed to allocate uniform buffer memory");
			return false;
		}

		vkBindBufferMemory(m_Device, rFrameData.m_UniformBuffer, rFrameData.m_UniformAllocation.m_Memory, 0);
		rFrameData.m_pUniformData = static_cast<uint8*>(rFrameData.m_UniformAllocation.m_pMappedData);

		// Descriptor pool, more are chained by AllocateDescriptorSets when a frame needs them
		const VkDescriptorPool DescriptorPool = CreateDescriptorPool();
		if (DescriptorPool == VK_NULL_HANDLE)
			return false;

		rFrameData.m_DescriptorPools.PushBack(DescriptorPool);

		// Binary semaphore for image availability
		VkSemaphoreCreateInfo BinarySemaphoreInfo{};
		BinarySemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		if (vkCreateSemaphore(m_Device, &BinarySemaphoreInfo, nullptr, &rFrameData.m_ImageAvailable) != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] Failed to create binary semaphores");
			return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	DestroyFrameData
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::DestroyFrameData()
{
	for (int iFrame = 0; iFrame < F_VULKAN_FRAMES_IN_FLIGHT; iFrame++)
	{
		LFrameData& rFrameData = m_aFrameData[iFrame];

		for (int iRelease = 0; iRelease < rFrameData.m_StagingReleases.GetNum(); iRelease++)
		{
			vkDestroyBuffer(m_Device, rFrameData.m_StagingReleases[iRelease].m_Buffer, nullptr);
			m_MemoryAllocator.Free(rFrameData.m_StagingReleases[iRelease].m_Allocation);
		}
		rFrameData.m_StagingReleases.Clear();

		for (int iPool = 0; iPool < rFrameData.m_DescriptorPools.GetNum(); iPool++)
			vkDestroyDescriptorPool(m_Device, rFrameData.m_DescriptorPools[iPool], nullptr);
		rFrameData.m_DescriptorPools.Clear();
		rFrameData.m_iDescriptorPool = 0;

		if (rFrameData.m_ImageAvailable != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(m_Device, rFrameData.m_ImageAvailable, nullptr);
			rFrameData.m_ImageAvailable = VK_NULL_HANDLE;
		}
		if (rFrameData.m_UniformBuffer != VK_NULL_HANDLE)
		{
			vkDestroyBuffer(m_Device, rFrameData.m_UniformBuffer, nullptr);
			m_MemoryAllocator.Free(rFrameData.m_UniformAllocation);
			rFrameData.m_UniformBuffer = VK_NULL_HANDLE;
			rFrameData.m_pUniformData = nullptr;
		}
		if (rFrameData.m_CommandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(m_Device, rFrameData.m_CommandPool, nullptr);
			rFrameData.m_CommandPool = VK_NULL_HANDLE;
		}
	}
}

// ----------------------------------------------------------------
// Function:	CreateDescriptorPool
// Description:	Size a pool for the expected draws per frame of the app, more are chained only for frames above it
// ----------------------------------------------------------------
VkDescriptorPool FGpuContext_Vulkan::CreateDescriptorPool()
{
	// Per allocation costs mirror the graphics and compute set layouts in FGpuPipelineCache_Vulkan
	// Every descriptor type is sized for the costlier of a draw and a compute dispatch so all run out together
	const uint32 nSamplers = 2 * F_GPU_MAX_TEXTURE_BINDINGS;
	const uint32 nUniformBuffers = 2 * F_GPU_MAX_CONSTANT_BINDINGS;
	const uint32 nStorageBuffers = 2 * F_GPU_MAX_STORAGE_BINDINGS;
	const uint32 nStorageImages = F_GPU_MAX_TEXTURE_BINDINGS;
	const uint32 nAllocations = m_nDescriptorPoolDraws;

	VkDescriptorPoolSize aPoolSizes[4]{};
	aPoolSizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	aPoolSizes[0].descriptorCount = nAllocations * nSamplers;
	aPoolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	aPoolSizes[1].descriptorCount = nAllocations * nUniformBuffers;
	aPoolSizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	aPoolSizes[2].descriptorCount = nAllocations * nStorageBuffers;
	aPoolSizes[3].type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
	aPoolSizes[3].descriptorCount = nAllocations * nStorageImages;

	VkDescriptorPoolCreateInfo DescriptorPoolInfo{};
	DescriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	DescriptorPoolInfo.maxSets = nAllocations * 5;
	DescriptorPoolInfo.poolSizeCount = 4;
	DescriptorPoolInfo.pPoolSizes = aPoolSizes;

	VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;
	if (vkCreateDescriptorPool(m_Device, &DescriptorPoolInfo, nullptr, &DescriptorPool) != VK_SUCCESS)
	{
		FLog::Error("[VulkanDrv] Failed to create frame local descriptor pool");
		return VK_NULL_HANDLE;
	}

	return DescriptorPool;
}

// ----------------------------------------------------------------
// Function:	AllocateDescriptorSets
// Description:	Pools stay chained to the frame slot after it is reset, so a frame only creates pools beyond the previous peak
// ----------------------------------------------------------------
bool FGpuContext_Vulkan::AllocateDescriptorSets(LFrameData& rFrameData, const VkDescriptorSetLayout* pLayouts, VkDescriptorSet* pSets)
{
	VkDescriptorSetAllocateInfo SetAllocInfo{};
	SetAllocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	SetAllocInfo.descriptorPool = rFrameData.m_DescriptorPools[rFrameData.m_iDescriptorPool];
	SetAllocInfo.descriptorSetCount = 5;
	SetAllocInfo.pSetLayouts = pLayouts;

	const VkResult Result = vkAllocateDescriptorSets(m_Device, &SetAllocInfo, pSets);
	if (Result == VK_SUCCESS)
		return true;
	if (Result != VK_ERROR_OUT_OF_POOL_MEMORY && Result != VK_ERROR_FRAGMENTED_POOL)
		return false;

	// Move to the next pool, creating it when this frame has gone past the previous peak
	rFrameData.m_iDescriptorPool++;
	if (rFrameData.m_iDescriptorPool == uint32(rFrameData.m_DescriptorPools.GetNum()))
	{
		const VkDescriptorPool DescriptorPool = CreateDescriptorPool();
		if (DescriptorPool == VK_NULL_HANDLE)
		{
			rFrameData.m_iDescriptorPool--;
			return false;
		}

		rFrameData.m_DescriptorPools.PushBack(DescriptorPool);
	}

	SetAllocInfo.descriptorPool = rFrameData.m_DescriptorPools[rFrameData.m_iDescriptorPool];
	return vkAllocateDescriptorSets(m_Device, &SetAllocInfo, pSets) == VK_SUCCESS;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	Destroy all Vulkan resources
// ----------------------------------------------------------------
void FGpuContext_Vulkan::Destroy()
{
	if (m_Device != VK_NULL_HANDLE)
		vkDeviceWaitIdle(m_Device);

	DestroyBuiltinSamplers();
	m_ResourceManager.Reset();

	SavePipelineCache();
	m_PipelineCache.Destroy();
	m_ComputePipelineCache.Destroy();
	m_ShaderRegistry.Reset();
	m_TransferManager.Reset();

	DestroySwapchain();
	DestroyFrameData();

	if (m_TimelineSemaphore != VK_NULL_HANDLE)
	{
		vkDestroySemaphore(m_Device, m_TimelineSemaphore, nullptr);
		m_TimelineSemaphore = VK_NULL_HANDLE;
	}

	m_MemoryAllocator.Destroy();

	if (m_Device != VK_NULL_HANDLE)
	{
		vkDestroyDevice(m_Device, nullptr);
		m_Device = VK_NULL_HANDLE;
	}

	if (m_Surface != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
		m_Surface = VK_NULL_HANDLE;
	}

	if (m_DebugMessenger != VK_NULL_HANDLE)
	{
		auto DestroyDebugMessenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_Instance, "vkDestroyDebugUtilsMessengerEXT"));
		if (DestroyDebugMessenger != nullptr)
			DestroyDebugMessenger(m_Instance, m_DebugMessenger, nullptr);

		m_DebugMessenger = VK_NULL_HANDLE;
	}

	if (m_Instance != VK_NULL_HANDLE)
	{
		vkDestroyInstance(m_Instance, nullptr);
		m_Instance = VK_NULL_HANDLE;
	}
}

// ----------------------------------------------------------------
// Function:	StageShaderBinary
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::StageShaderBinary(FGpuShaderBinary&& Binary)
{
	m_ShaderRegistry->StageShaderBinary(FMove(Binary));
}

// ----------------------------------------------------------------
// Function:	CommitShaderBinaries
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::CommitShaderBinaries()
{
	if (m_ShaderRegistry->CommitStagedShaderBinaries())
	{
		m_PipelineCache.ClearPipelines();
		m_ComputePipelineCache.ClearPipelines();
	}
}

// ----------------------------------------------------------------
// Function:	GetLastCompletedId
// Description:	Query the timeline semaphore to determine the last completed submission
// ----------------------------------------------------------------
uint64 FGpuContext_Vulkan::GetLastCompletedId() const
{
	if (m_TimelineSemaphore == VK_NULL_HANDLE)
		return 0;

	if (IsDeviceLost())
		return GetLastSubmittedId();

	uint64 TimelineValue = 0;
	if (vkGetSemaphoreCounterValue(m_Device, m_TimelineSemaphore, &TimelineValue) == VK_ERROR_DEVICE_LOST)
		TimelineValue = GetLastSubmittedId();

	return TimelineValue;
}

// ----------------------------------------------------------------
// Function:	Dispatch
// Description:	Submit a command buffer for execution on the GPU
// ----------------------------------------------------------------
void FGpuContext_Vulkan::Dispatch(FGpuCommandBufferDesc& Buffer)
{
	F_UNUSED const int InitialBeginRenderCount = m_BeginRenderCount;

	FGpuTransferManager_Vulkan* pTransferManager = static_cast<FGpuTransferManager_Vulkan*>(m_TransferManager.GetPtr());

	SortCommandBuffer(Buffer);

	// Select frame slot and wait for it to be available
	m_FrameIndex = (m_FrameIndex + 1) % F_VULKAN_FRAMES_IN_FLIGHT;

	LFrameData& rFrameData = m_aFrameData[m_FrameIndex];
	if (rFrameData.m_SubmitId > 0 && !IsDeviceLost())
	{
		const uint64 WaitValue = rFrameData.m_SubmitId;
		VkSemaphoreWaitInfo WaitInfo{};
		WaitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
		WaitInfo.semaphoreCount = 1;
		WaitInfo.pSemaphores = &m_TimelineSemaphore;
		WaitInfo.pValues = &WaitValue;

		if (vkWaitSemaphores(m_Device, &WaitInfo, UINT64_MAX) == VK_ERROR_DEVICE_LOST)
			SetDeviceLost("vkWaitSemaphores");
	}

	// Lost device skips all GPU work but the submission counter still advances so queued deletes are released
	if (IsDeviceLost())
	{
		m_LastSubmittedId.store(m_LastSubmittedId.load(std::memory_order_relaxed) + 1, std::memory_order_release);
		FlushDeleteQueue();
		return;
	}

	// Release staging resources from the completed frame
	for (int iRelease = 0; iRelease < rFrameData.m_StagingReleases.GetNum(); iRelease++)
	{
		vkDestroyBuffer(m_Device, rFrameData.m_StagingReleases[iRelease].m_Buffer, nullptr);
		m_MemoryAllocator.Free(rFrameData.m_StagingReleases[iRelease].m_Allocation);
	}
	rFrameData.m_StagingReleases.Clear();

	// Reset command pool and begin recording
	vkResetCommandPool(m_Device, rFrameData.m_CommandPool, 0);
	for (uint32 iPool = 0; iPool <= rFrameData.m_iDescriptorPool; iPool++)
		vkResetDescriptorPool(m_Device, rFrameData.m_DescriptorPools[iPool], 0);
	rFrameData.m_iDescriptorPool = 0;
	rFrameData.m_UniformOffset = 0;
	m_bSwapchainUsedThisFrame = false;

	// Admit queued resources before graphics recording so their initial copies use the transfer queue
	m_ResourceManager->Process();

	VkCommandBufferBeginInfo BeginInfo{};
	BeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	BeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(rFrameData.m_CommandBuffer, &BeginInfo);

	// Dispatch is the only writer of m_LastSubmittedId so the id this submission signals is known before recording
	const uint64 SignalValue = m_LastSubmittedId.load(std::memory_order_relaxed) + 1;

	// Acquire completed initial transfers, then flush dynamic uploads through the graphics command buffer
	pTransferManager->FlushInitialResourceAcquires(rFrameData.m_CommandBuffer);
	pTransferManager->FlushQueuedUploads(rFrameData.m_CommandBuffer, SignalValue);

	// Dispatch all commands
	DispatchCommands(rFrameData.m_CommandBuffer, Buffer.m_ppCommands, Buffer.m_nCommands);
	m_Stat.EndDispatch(rFrameData.m_UniformOffset, F_VULKAN_UNIFORM_BUFFER_SIZE);

	vkEndCommandBuffer(rFrameData.m_CommandBuffer);

	// Build submit info
	m_LastSubmittedId.store(SignalValue, std::memory_order_release);
	rFrameData.m_SubmitId = SignalValue;

	// +1 for completed initial-resource transfers and +1 for swapchain image available
	VkSemaphoreSubmitInfo aWaitSemaphores[2]{};
	VkSemaphoreSubmitInfo aSignalSemaphores[2]{};
	int nWaitSemaphores = 0;
	int nSignalSemaphores = 0;
	const uint64 TransferWaitValue = pTransferManager->TakeInitialResourceWaitValue();
	if (TransferWaitValue > 0)
	{
		aWaitSemaphores[nWaitSemaphores].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		aWaitSemaphores[nWaitSemaphores].semaphore = pTransferManager->GetInitialResourceTimelineSemaphore();
		aWaitSemaphores[nWaitSemaphores].value = TransferWaitValue;
		aWaitSemaphores[nWaitSemaphores].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		nWaitSemaphores++;
	}

	// Timeline signal (always)
	aSignalSemaphores[nSignalSemaphores].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
	aSignalSemaphores[nSignalSemaphores].semaphore = m_TimelineSemaphore;
	aSignalSemaphores[nSignalSemaphores].value = SignalValue;
	aSignalSemaphores[nSignalSemaphores].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
	nSignalSemaphores++;

	if (m_bSwapchainUsedThisFrame)
	{
		// Wait for image available
		aWaitSemaphores[nWaitSemaphores].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		aWaitSemaphores[nWaitSemaphores].semaphore = rFrameData.m_ImageAvailable;
		aWaitSemaphores[nWaitSemaphores].stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		nWaitSemaphores++;

		// Signal render complete (swapchain image specific semaphore)
		aSignalSemaphores[nSignalSemaphores].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		aSignalSemaphores[nSignalSemaphores].semaphore = m_aRenderComplete[m_CurrentSwapchainImageIndex];
		aSignalSemaphores[nSignalSemaphores].stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		nSignalSemaphores++;
	}

	VkCommandBufferSubmitInfo CommandBufferSubmitInfo{};
	CommandBufferSubmitInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	CommandBufferSubmitInfo.commandBuffer = rFrameData.m_CommandBuffer;

	VkSubmitInfo2 SubmitInfo2{};
	SubmitInfo2.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	SubmitInfo2.waitSemaphoreInfoCount = nWaitSemaphores;
	SubmitInfo2.pWaitSemaphoreInfos = nWaitSemaphores > 0 ? aWaitSemaphores : nullptr;
	SubmitInfo2.commandBufferInfoCount = 1;
	SubmitInfo2.pCommandBufferInfos = &CommandBufferSubmitInfo;
	SubmitInfo2.signalSemaphoreInfoCount = nSignalSemaphores;
	SubmitInfo2.pSignalSemaphoreInfos = aSignalSemaphores;

	const VkResult SubmitResult = vkQueueSubmit2(m_GraphicsQueue, 1, &SubmitInfo2, VK_NULL_HANDLE);
	if (SubmitResult == VK_ERROR_DEVICE_LOST)
		SetDeviceLost("vkQueueSubmit2");
	else if (SubmitResult != VK_SUCCESS)
		FLog::Error("[VulkanDrv] vkQueueSubmit2 failed (%d)", int(SubmitResult));

	// Present if swapchain was used
	if (m_bSwapchainUsedThisFrame && !IsDeviceLost())
	{
		VkPresentInfoKHR PresentInfo{};
		PresentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		PresentInfo.waitSemaphoreCount = 1;
		PresentInfo.pWaitSemaphores = &m_aRenderComplete[m_CurrentSwapchainImageIndex];
		PresentInfo.swapchainCount = 1;
		PresentInfo.pSwapchains = &m_Swapchain;
		PresentInfo.pImageIndices = &m_CurrentSwapchainImageIndex;

		const VkResult PresentResult = vkQueuePresentKHR(m_GraphicsQueue, &PresentInfo);
		if (PresentResult == VK_ERROR_OUT_OF_DATE_KHR || PresentResult == VK_SUBOPTIMAL_KHR)
		{
			m_bRecreateSwapchain = true;
		}
		else if (PresentResult == VK_ERROR_SURFACE_LOST_KHR)
		{
			FLog::Warning("[VulkanDrv] Surface lost on present, recreating");
			m_bRecreateSurface = true;
			m_bRecreateSwapchain = true;
		}
		else if (PresentResult == VK_ERROR_DEVICE_LOST)
		{
			SetDeviceLost("vkQueuePresentKHR");
		}
		else if (PresentResult != VK_SUCCESS)
		{
			FLog::Error("[VulkanDrv] vkQueuePresentKHR failed (%d)", int(PresentResult));
		}
	}

	if (Buffer.m_Flags & F_GPU_CMDBUFFERFLAG_SYNC_GPU)
		WaitForGpuIdle();

	F_ASSERT_MSG(m_BeginRenderCount == InitialBeginRenderCount, "Mismatching begin/end render commands");
}

// ----------------------------------------------------------------
// Function:	DispatchAndFence
// Description:	Dispatch command buffer and return a fence for the caller to wait on
// ----------------------------------------------------------------
FGpuFence* FGpuContext_Vulkan::DispatchAndFence(FGpuCommandBufferDesc& Buffer)
{
	Dispatch(Buffer);
	return new FGpuFence_Vulkan(this, m_LastSubmittedId.load(std::memory_order_relaxed));
}

// ----------------------------------------------------------------
// Function:	WaitForGpuIdle
// Description:	Block until all submitted work has completed
// ----------------------------------------------------------------
void FGpuContext_Vulkan::WaitForGpuIdle()
{
	vkDeviceWaitIdle(m_Device);
}

// ----------------------------------------------------------------
// Function:	TransitionSwapchainImage
// Description:	Emit a pipeline barrier to transition a swapchain image layout
// ----------------------------------------------------------------
void FGpuContext_Vulkan::TransitionSwapchainImage(VkCommandBuffer CommandBuffer, VkImage Image, VkImageLayout OldLayout, VkImageLayout NewLayout)
{
	VkImageMemoryBarrier2 Barrier{};
	Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;

	if (OldLayout == VK_IMAGE_LAYOUT_UNDEFINED && NewLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
	{
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; // Same stage as the image available semaphore wait, so the transition waits for the presentation engine
		Barrier.srcAccessMask = VK_ACCESS_2_NONE;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		Barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	}
	else if (OldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && NewLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
	{
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		Barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; // Same stage as the render complete semaphore signal, so present waits for the transition
		Barrier.dstAccessMask = VK_ACCESS_2_NONE;
	}
	else
	{
		Barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		Barrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
		Barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		Barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
	}

	Barrier.oldLayout = OldLayout;
	Barrier.newLayout = NewLayout;
	Barrier.image = Image;
	Barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	Barrier.subresourceRange.baseMipLevel = 0;
	Barrier.subresourceRange.levelCount = 1;
	Barrier.subresourceRange.baseArrayLayer = 0;
	Barrier.subresourceRange.layerCount = 1;

	VkDependencyInfo DependencyInfo{};
	DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	DependencyInfo.imageMemoryBarrierCount = 1;
	DependencyInfo.pImageMemoryBarriers = &Barrier;

	vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
}

// ----------------------------------------------------------------
// Function:	TransitionImageLayout
// Description:	Transition a texture to the requested layout using sync2
// ----------------------------------------------------------------
void FGpuContext_Vulkan::TransitionImageLayout(VkCommandBuffer CommandBuffer, FGpuTexture_Vulkan* pTexture, VkImageLayout TargetLayout)
{
	const VkImageLayout CurrentLayout = pTexture->GetCurrentLayout();
	if (CurrentLayout != TargetLayout)
	{
		VkImageMemoryBarrier2 Barrier{};
		Barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		Barrier.oldLayout = CurrentLayout;
		Barrier.newLayout = TargetLayout;
		Barrier.image = pTexture->GetImage();
		Barrier.subresourceRange.aspectMask = pTexture->GetAspectFlags();
		Barrier.subresourceRange.baseMipLevel = 0;
		Barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
		Barrier.subresourceRange.baseArrayLayer = 0;
		Barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
		Barrier.srcStageMask = CurrentLayout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		Barrier.srcAccessMask = CurrentLayout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_ACCESS_2_NONE : VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
		if (TargetLayout == VK_IMAGE_LAYOUT_GENERAL)
		{
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
		}
		else if (TargetLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
		{
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
		}
		else
		{
			Barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
			Barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
		}

		VkDependencyInfo DependencyInfo{};
		DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		DependencyInfo.imageMemoryBarrierCount = 1;
		DependencyInfo.pImageMemoryBarriers = &Barrier;

		vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);
		pTexture->SetCurrentLayout(TargetLayout);
	}
}

// ----------------------------------------------------------------
// Function:	DispatchCommands
// Description:	Process all GPU commands in a command buffer
// ----------------------------------------------------------------
void FGpuContext_Vulkan::DispatchCommands(VkCommandBuffer CommandBuffer, const FGpuCommand* const* ppCommands, int nCommands)
{
	LFrameData& rFrameData = m_aFrameData[m_FrameIndex];

	for (int iCommand = 0; iCommand < nCommands; iCommand++)
	{
		const FGpuCommand* pCommand = ppCommands[iCommand];

		// Update viewport if inside a render pass and viewport has changed
		if (m_BeginRenderCount > 0 && pCommand->m_Viewport && pCommand->m_Viewport != m_ActiveViewport)
		{
			m_ActiveViewport = pCommand->m_Viewport;
			VkViewport Viewport{};
			Viewport.x = float32(pCommand->m_ViewportX);
			Viewport.y = float32(pCommand->m_ViewportY + pCommand->m_ViewportH);
			Viewport.width = float32(pCommand->m_ViewportW);
			Viewport.height = -float32(pCommand->m_ViewportH);
			Viewport.minDepth = 0.0f;
			Viewport.maxDepth = 1.0f;
			vkCmdSetViewport(CommandBuffer, 0, 1, &Viewport);
		}

		switch (pCommand->m_Type)
		{
			case F_GPU_COMMAND_CHAIN:
			{
				const FGpuCommand_Chain* pCommandData = static_cast<const FGpuCommand_Chain*>(pCommand);
				DispatchCommands(CommandBuffer, pCommandData->m_ppCommands, pCommandData->m_nCommands);
				break;
			}
			case F_GPU_COMMAND_BEGIN_RENDER:
			{
				const FGpuCommand_BeginRender* pCommandData = static_cast<const FGpuCommand_BeginRender*>(pCommand);
				const FGpuFramebuffer* pFramebuffer = pCommandData->m_pFramebuffer;
				const auto ClearFlags = pCommandData->m_ClearFlags;
				const uint32 BarrierFlags = pCommandData->m_BarrierFlags | CollectRenderBarrierFlags(ppCommands, nCommands, iCommand);
				InsertMemoryBarrier(CommandBuffer, BarrierFlags, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT);

				VkRenderingAttachmentInfo aColorAttachmentInfos[F_GPU_MAX_COLOR_ATTACHMENTS]{};
				VkRenderingAttachmentInfo DepthAttachmentInfo{};
				VkRenderingAttachmentInfo StencilAttachmentInfo{};
				int nColorAttachments = 0;
				int RenderWidth = 0;
				int RenderHeight = 0;
				bool bHasDepth = false;
				bool bHasStencil = false;

				if (pFramebuffer)
				{
					nColorAttachments = pFramebuffer->GetNumColorAttachments();
					bHasDepth = pFramebuffer->GetDepthAttachment() != nullptr;
					RenderWidth = pFramebuffer->GetWidth();
					RenderHeight = pFramebuffer->GetHeight();

					m_nActiveColorAttachments = nColorAttachments;

					for (int iAttachment = 0; iAttachment < nColorAttachments; iAttachment++)
					{
						FGpuTexture_Vulkan* pColorTexture = static_cast<FGpuTexture_Vulkan*>(pFramebuffer->GetColorAttachment(iAttachment));
						F_ASSERT(pColorTexture != nullptr);

						TransitionImageLayout(CommandBuffer, pColorTexture, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
						m_apActiveColorTextures[iAttachment] = pColorTexture;

						VkRenderingAttachmentInfo& rAttachment = aColorAttachmentInfos[iAttachment];
						rAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
						rAttachment.imageView = pColorTexture->GetImageView();
						rAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
						rAttachment.loadOp = (ClearFlags & F_GPU_CLEAR_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : (ClearFlags & F_GPU_LOAD_COLOR) ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
						rAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

						if (ClearFlags & F_GPU_CLEAR_COLOR)
						{
							rAttachment.clearValue.color.float32[0] = pCommandData->m_Color.GetRedF32();
							rAttachment.clearValue.color.float32[1] = pCommandData->m_Color.GetGreenF32();
							rAttachment.clearValue.color.float32[2] = pCommandData->m_Color.GetBlueF32();
							rAttachment.clearValue.color.float32[3] = pCommandData->m_Color.GetAlphaF32();
						}

						m_aActiveColorFormats[iAttachment] = pColorTexture->GetVulkanFormat();
					}

					if (bHasDepth)
					{
						FGpuTexture_Vulkan* pDepthTexture = static_cast<FGpuTexture_Vulkan*>(pFramebuffer->GetDepthAttachment());
						F_ASSERT(pDepthTexture != nullptr);

						TransitionImageLayout(CommandBuffer, pDepthTexture, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
						m_pActiveDepthTexture = pDepthTexture;

						DepthAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
						DepthAttachmentInfo.imageView = pDepthTexture->GetImageView();
						DepthAttachmentInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
						DepthAttachmentInfo.loadOp = (ClearFlags & F_GPU_CLEAR_DEPTH) ? VK_ATTACHMENT_LOAD_OP_CLEAR : (ClearFlags & F_GPU_LOAD_DEPTH) ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
						DepthAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

						if (ClearFlags & F_GPU_CLEAR_DEPTH)
							DepthAttachmentInfo.clearValue.depthStencil.depth = pCommandData->m_Depth;

						// For depth+stencil formats, stencil attachment must also be provided
						bHasStencil = (pDepthTexture->GetAspectFlags() & VK_IMAGE_ASPECT_STENCIL_BIT) != 0;
						if (bHasStencil)
						{
							StencilAttachmentInfo = DepthAttachmentInfo;
							StencilAttachmentInfo.loadOp = (ClearFlags & F_GPU_CLEAR_STENCIL) ? VK_ATTACHMENT_LOAD_OP_CLEAR : (ClearFlags & F_GPU_LOAD_STENCIL) ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
							if (ClearFlags & F_GPU_CLEAR_STENCIL)
								StencilAttachmentInfo.clearValue.depthStencil.stencil = pCommandData->m_Stencil;
						}

						m_ActiveDepthFormat = pDepthTexture->GetVulkanFormat();
					}
					else
					{
						m_ActiveDepthFormat = VK_FORMAT_UNDEFINED;
						m_pActiveDepthTexture = nullptr;
					}
				}
				else
				{
					// Store new settings, a change after this frame acquired waits for the next frame
					// Size change recreates even when the surface dictates the extent, some drivers only report the old size at present and lose that frame
					if (pCommandData->m_pSwapchainDesc != nullptr && *pCommandData->m_pSwapchainDesc != m_SwapchainDesc)
					{
						const FGpuSwapchainDesc& rDesc = *pCommandData->m_pSwapchainDesc;
						m_bRecreateSwapchain |= rDesc.m_SwapInterval != m_SwapchainDesc.m_SwapInterval;
						m_bRecreateSwapchain |= rDesc.m_Size != m_SwapchainDesc.m_Size;
						m_SwapchainDesc = rDesc;
					}

					// Without a swapchain image the pass still counts but records nothing until the pass ends
					if (!AcquireSwapchainImage())
					{
						m_bSkipRenderPass = true;
						m_BeginRenderCount++;
						break;
					}

					m_bSwapchainUsedThisFrame = true;
					TransitionSwapchainImage(CommandBuffer, m_SwapchainImages[m_CurrentSwapchainImageIndex], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

					VkRenderingAttachmentInfo& rAttachment = aColorAttachmentInfos[0];
					rAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
					rAttachment.imageView = m_SwapchainImageViews[m_CurrentSwapchainImageIndex];
					rAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
					rAttachment.loadOp = (ClearFlags & F_GPU_CLEAR_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : (ClearFlags & F_GPU_LOAD_COLOR) ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
					rAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

					if (ClearFlags & F_GPU_CLEAR_COLOR)
					{
						rAttachment.clearValue.color.float32[0] = pCommandData->m_Color.GetRedF32();
						rAttachment.clearValue.color.float32[1] = pCommandData->m_Color.GetGreenF32();
						rAttachment.clearValue.color.float32[2] = pCommandData->m_Color.GetBlueF32();
						rAttachment.clearValue.color.float32[3] = pCommandData->m_Color.GetAlphaF32();
					}

					nColorAttachments = 1;
					m_nActiveColorAttachments = 1;
					m_aActiveColorFormats[0] = m_SwapchainFormat;
					m_apActiveColorTextures[0] = nullptr; // swapchain image, no texture transition needed
					m_ActiveDepthFormat = VK_FORMAT_UNDEFINED;
					m_pActiveDepthTexture = nullptr;
					RenderWidth = int(m_SwapchainExtent.width);
					RenderHeight = int(m_SwapchainExtent.height);
				}

				m_BeginRenderCount++;
				m_ActiveViewport = 0;

				// vkCmdBeginRendering supports 0 color attachments (depth-only pass)
				VkRenderingInfo RenderingInfo{};
				RenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
				RenderingInfo.renderArea.offset = { 0, 0 };
				RenderingInfo.renderArea.extent = { uint32(RenderWidth), uint32(RenderHeight) };
				RenderingInfo.layerCount = 1;
				RenderingInfo.colorAttachmentCount = nColorAttachments;
				RenderingInfo.pColorAttachments = aColorAttachmentInfos;
				RenderingInfo.pDepthAttachment = bHasDepth ? &DepthAttachmentInfo : nullptr;
				RenderingInfo.pStencilAttachment = bHasStencil ? &StencilAttachmentInfo : nullptr;

				vkCmdBeginRendering(CommandBuffer, &RenderingInfo);

				// Set default full viewport with negative-height flip (matches SDL Vulkan backend)
				VkViewport InitViewport{};
				InitViewport.x = 0.0f;
				InitViewport.y = float32(RenderHeight);
				InitViewport.width = float32(RenderWidth);
				InitViewport.height = -float32(RenderHeight);
				InitViewport.minDepth = 0.0f;
				InitViewport.maxDepth = 1.0f;
				vkCmdSetViewport(CommandBuffer, 0, 1, &InitViewport);

				// Default scissor to full render area
				VkRect2D DefaultScissor{};
				DefaultScissor.offset = { 0, 0 };
				DefaultScissor.extent = { uint32(RenderWidth), uint32(RenderHeight) };
				vkCmdSetScissor(CommandBuffer, 0, 1, &DefaultScissor);
				break;
			}
			case F_GPU_COMMAND_RENDER_GEOMETRY:
			{
				if (m_BeginRenderCount <= 0)
					LogBeginEndRenderMismatch(ppCommands, nCommands, iCommand);

				if (m_bSkipRenderPass)
					break;

				const FGpuCommand_Geometry* pCommandData = static_cast<const FGpuCommand_Geometry*>(pCommand);
				RenderGeometry(CommandBuffer, pCommandData);
				break;
			}
			case F_GPU_COMMAND_END_RENDER:
			{
				if (m_BeginRenderCount <= 0)
					LogBeginEndRenderMismatch(ppCommands, nCommands, iCommand);

				if (m_BeginRenderCount > 0 && !m_bSkipRenderPass)
				{
					vkCmdEndRendering(CommandBuffer);

					// Transition swapchain image to present layout
					if (m_bSwapchainUsedThisFrame && m_BeginRenderCount == 1)
						TransitionSwapchainImage(CommandBuffer, m_SwapchainImages[m_CurrentSwapchainImageIndex], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

					// Transition off-screen color attachments to shader-readable layout
					for (int i = 0; i < m_nActiveColorAttachments; i++)
					{
						if (m_apActiveColorTextures[i] != nullptr)
							TransitionImageLayout(CommandBuffer, m_apActiveColorTextures[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
					}

					// Transition off-screen depth attachment to shader-readable layout
					if (m_pActiveDepthTexture != nullptr)
						TransitionImageLayout(CommandBuffer, m_pActiveDepthTexture, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
				}

				m_bSkipRenderPass = false;
				m_BeginRenderCount--;
				break;
			}
			case F_GPU_COMMAND_COPY_BUFFER:
			{
				F_ASSERT_MSG(m_BeginRenderCount == 0, "COPY_BUFFER issued inside a render pass");

				const FGpuCommand_CopyBuffer* pCommandData = static_cast<const FGpuCommand_CopyBuffer*>(pCommand);

				size_t ResolvedBufferOffset = 0;
				FGpuBuffer_Vulkan* pBufferVulkan = FGpuBuffer_Vulkan::Get(pCommandData->m_pGpuBuffer, ResolvedBufferOffset);
				FGpuTransferBuffer_Vulkan* pTransferBufferVulkan = static_cast<FGpuTransferBuffer_Vulkan*>(pCommandData->m_pTransferBuffer);

				const uint32 Size = uint32(pCommandData->m_Size ? pCommandData->m_Size : pBufferVulkan->GetSize());
				const uint32 GpuBufferOffset = uint32(pCommandData->m_GpuBufferOffset + ResolvedBufferOffset);

				if (pTransferBufferVulkan->GetUsage() == FGpuTransferBufferUsage::UPLOAD)
				{
					// Transition destination to transfer-dst
					VkBufferMemoryBarrier2 BarrierInfo{};
					BarrierInfo.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
					BarrierInfo.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
					BarrierInfo.srcAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
					BarrierInfo.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
					BarrierInfo.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
					BarrierInfo.buffer = pBufferVulkan->GetBuffer();
					BarrierInfo.offset = GpuBufferOffset;
					BarrierInfo.size = Size;

					VkDependencyInfo DependencyInfo{};
					DependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
					DependencyInfo.bufferMemoryBarrierCount = 1;
					DependencyInfo.pBufferMemoryBarriers = &BarrierInfo;
					vkCmdPipelineBarrier2(CommandBuffer, &DependencyInfo);

					VkBufferCopy CopyRegion{};
					CopyRegion.srcOffset = pCommandData->m_TransferOffset;
					CopyRegion.dstOffset = GpuBufferOffset;
					CopyRegion.size = Size;
					vkCmdCopyBuffer(CommandBuffer, pTransferBufferVulkan->GetBuffer(), pBufferVulkan->GetBuffer(), 1, &CopyRegion);
				}
				else
				{
					VkBufferCopy CopyRegion{};
					CopyRegion.srcOffset = GpuBufferOffset;
					CopyRegion.dstOffset = pCommandData->m_TransferOffset;
					CopyRegion.size = Size;
					vkCmdCopyBuffer(CommandBuffer, pBufferVulkan->GetBuffer(), pTransferBufferVulkan->GetBuffer(), 1, &CopyRegion);
				}
				break;
			}
			case F_GPU_COMMAND_COPY_TEXTURE_TO_BUFFER:
			{
				F_ASSERT_MSG(m_BeginRenderCount == 0, "COPY_TEXTURE_TO_BUFFER issued inside a render pass");

				const FGpuCommand_CopyTextureToBuffer* pCommandData = static_cast<const FGpuCommand_CopyTextureToBuffer*>(pCommand);
				FGpuTexture* pTexture = pCommandData->m_pTexture;
				if (pTexture == nullptr || !pTexture->IsResident() || pCommandData->m_MipLevel < 0 || pCommandData->m_MipLevel >= pTexture->GetNumMipLevels())
				{
					F_ASSERT_MSG(false, "COPY_TEXTURE_TO_BUFFER requires a resident texture and valid mip level");
					break;
				}

				FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pTexture);
				FGpuTransferBuffer_Vulkan* pTransferBufferVulkan = static_cast<FGpuTransferBuffer_Vulkan*>(pCommandData->m_pTransferBuffer);

				const int Width = pTextureVulkan->GetMipWidth(pCommandData->m_MipLevel);
				const int Height = pTextureVulkan->GetMipHeight(pCommandData->m_MipLevel);

				// Transition to TRANSFER_SRC_OPTIMAL
				TransitionImageLayout(CommandBuffer, pTextureVulkan, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

				VkBufferImageCopy CopyRegion{};
				CopyRegion.bufferOffset = 0;
				CopyRegion.imageSubresource.aspectMask = pTextureVulkan->GetAspectFlags();
				CopyRegion.imageSubresource.mipLevel = pCommandData->m_MipLevel;
				CopyRegion.imageSubresource.baseArrayLayer = pCommandData->m_Layer;
				CopyRegion.imageSubresource.layerCount = 1;
				CopyRegion.imageOffset = { 0, 0, 0 };
				CopyRegion.imageExtent = { uint32(Width), uint32(Height), 1 };

				vkCmdCopyImageToBuffer(CommandBuffer, pTextureVulkan->GetImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, pTransferBufferVulkan->GetBuffer(), 1, &CopyRegion);

				// Transition back to shader read
				TransitionImageLayout(CommandBuffer, pTextureVulkan, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
				break;
			}
			case F_GPU_COMMAND_DISPATCH_COMPUTE:
			{
				F_ASSERT_MSG(m_BeginRenderCount == 0, "DISPATCH_COMPUTE issued inside a render pass");

				const FGpuCommand_DispatchCompute* pCommandData = static_cast<const FGpuCommand_DispatchCompute*>(pCommand);
				const FGpuComputeAttrib* pComputeAttrib = pCommandData->m_pComputeAttrib;
				F_ASSERT(pComputeAttrib != nullptr);

				const VkPipeline ComputePipeline = m_ComputePipelineCache.GetOrCreate(pComputeAttrib->m_Shader.GetHash(), pComputeAttrib->m_ShaderCombination, *m_ShaderRegistry);
				if (ComputePipeline == VK_NULL_HANDLE)
					break;

				vkCmdBindPipeline(CommandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, ComputePipeline);

				const VkPipelineLayout ComputeLayout = m_PipelineCache.GetComputePipelineLayout();

				// Allocate 5 descriptor sets from the frame local pool
				const VkDescriptorSetLayout aComputeLayouts[5] =
				{
					m_PipelineCache.GetSamplerSetLayout(),
					m_PipelineCache.GetStorageSetLayout(),
					m_PipelineCache.GetUBOSetLayout(),
					m_PipelineCache.GetStorageSetLayout(),
					m_PipelineCache.GetStorageImageSetLayout(),
				};

				VkDescriptorSet aComputeSets[5]{};
				if (!AllocateDescriptorSets(rFrameData, aComputeLayouts, aComputeSets))
				{
					FLog::Warning("[VulkanDrv] Failed to allocate descriptor sets for compute dispatch");
					break;
				}

				// Set 0: sampled textures
				{
					VkWriteDescriptorSet aWrites[F_GPU_MAX_TEXTURE_BINDINGS]{};
					VkDescriptorImageInfo aImageInfos[F_GPU_MAX_TEXTURE_BINDINGS]{};
					int nWrites = 0;

					for (int iTexture = 0; iTexture < F_GPU_MAX_TEXTURE_BINDINGS; iTexture++)
					{
						FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pComputeAttrib->m_pTextures[iTexture]);
						FGpuSampler_Vulkan* pSamplerVulkan = GetResolvedSampler(pComputeAttrib, iTexture);
						if (pTextureVulkan == nullptr || pSamplerVulkan == nullptr)
							continue;

						aImageInfos[nWrites].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						aImageInfos[nWrites].imageView = pTextureVulkan->GetImageView();
						aImageInfos[nWrites].sampler = pSamplerVulkan->GetSampler();

						aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						aWrites[nWrites].dstSet = aComputeSets[0];
						aWrites[nWrites].dstBinding = iTexture;
						aWrites[nWrites].descriptorCount = 1;
						aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
						aWrites[nWrites].pImageInfo = &aImageInfos[nWrites];
						nWrites++;
					}

					if (nWrites > 0)
						vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
				}

				// Set 1: read-write storage buffers
				{
					VkWriteDescriptorSet aWrites[F_GPU_MAX_STORAGE_BINDINGS]{};
					VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_STORAGE_BINDINGS]{};
					int nWrites = 0;

					for (int iBuffer = 0; iBuffer < F_GPU_MAX_STORAGE_BINDINGS; iBuffer++)
					{
						FGpuBuffer* pBuffer = pComputeAttrib->m_pStorageBuffersRW[iBuffer];
						if (pBuffer == nullptr)
							continue;

						size_t BufferOffset = 0;
						FGpuBuffer_Vulkan* pBufferVulkan = FGpuBuffer_Vulkan::Get(pBuffer, BufferOffset);

						aBufferInfos[nWrites].buffer = pBufferVulkan->GetBuffer();
						aBufferInfos[nWrites].offset = BufferOffset;
						aBufferInfos[nWrites].range = pBuffer->GetSize();

						aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						aWrites[nWrites].dstSet = aComputeSets[1];
						aWrites[nWrites].dstBinding = iBuffer;
						aWrites[nWrites].descriptorCount = 1;
						aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
						aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
						nWrites++;
					}

					if (nWrites > 0)
						vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
				}

				// Set 2: uniform buffers
				{
					VkWriteDescriptorSet aWrites[F_GPU_MAX_CONSTANT_BINDINGS]{};
					VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_CONSTANT_BINDINGS]{};
					int nWrites = 0;

					for (int iConstantBuffer = 0; iConstantBuffer < F_GPU_MAX_CONSTANT_BINDINGS; iConstantBuffer++)
					{
						const FGpuShaderConstants& Constants = pComputeAttrib->m_ShaderConstants[iConstantBuffer];
						if (!Constants.m_pData)
							continue;

						const uint32 AlignedSize = uint32((Constants.m_Size + m_MinUniformBufferOffsetAlignment - 1) & ~(m_MinUniformBufferOffsetAlignment - 1));
						const uint32 SlotOffset = AllocateUniformSlot(AlignedSize);

						FMemory::Copy(rFrameData.m_pUniformData + SlotOffset, Constants.m_pData, Constants.m_Size);

						aBufferInfos[nWrites].buffer = rFrameData.m_UniformBuffer;
						aBufferInfos[nWrites].offset = SlotOffset;
						aBufferInfos[nWrites].range = Constants.m_Size;

						aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						aWrites[nWrites].dstSet = aComputeSets[2];
						aWrites[nWrites].dstBinding = iConstantBuffer;
						aWrites[nWrites].descriptorCount = 1;
						aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
						aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
						nWrites++;
					}

					if (nWrites > 0)
						vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
				}

				// Set 3: read-only storage buffers
				{
					VkWriteDescriptorSet aWrites[F_GPU_MAX_STORAGE_BINDINGS]{};
					VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_STORAGE_BINDINGS]{};
					int nWrites = 0;

					for (int iBuffer = 0; iBuffer < F_GPU_MAX_STORAGE_BINDINGS; iBuffer++)
					{
						FGpuBuffer* pBuffer = pComputeAttrib->m_pStorageBuffers[iBuffer];
						if (pBuffer == nullptr)
							continue;

						size_t BufferOffset = 0;
						FGpuBuffer_Vulkan* pBufferVulkan = FGpuBuffer_Vulkan::Get(pBuffer, BufferOffset);

						aBufferInfos[nWrites].buffer = pBufferVulkan->GetBuffer();
						aBufferInfos[nWrites].offset = BufferOffset;
						aBufferInfos[nWrites].range = VK_WHOLE_SIZE;

						aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						aWrites[nWrites].dstSet = aComputeSets[3];
						aWrites[nWrites].dstBinding = iBuffer;
						aWrites[nWrites].descriptorCount = 1;
						aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
						aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
						nWrites++;
					}

					if (nWrites > 0)
						vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
				}

				// Set 4: read-write storage textures
				{
					VkWriteDescriptorSet aWrites[F_GPU_MAX_TEXTURE_BINDINGS]{};
					VkDescriptorImageInfo aImageInfos[F_GPU_MAX_TEXTURE_BINDINGS]{};
					int nWrites = 0;

					for (int iTexture = 0; iTexture < F_GPU_MAX_TEXTURE_BINDINGS; iTexture++)
					{
						FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pComputeAttrib->m_pStorageTexturesRW[iTexture]);
						if (pTextureVulkan == nullptr)
							continue;

						TransitionImageLayout(CommandBuffer, pTextureVulkan, VK_IMAGE_LAYOUT_GENERAL);
						aImageInfos[nWrites].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
						aImageInfos[nWrites].imageView = pTextureVulkan->GetStorageImageView(pComputeAttrib->m_aStorageTextureRWMipLevels[iTexture]);

						aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						aWrites[nWrites].dstSet = aComputeSets[4];
						aWrites[nWrites].dstBinding = iTexture;
						aWrites[nWrites].descriptorCount = 1;
						aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
						aWrites[nWrites].pImageInfo = &aImageInfos[nWrites];
						nWrites++;
					}

					if (nWrites > 0)
						vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
				}

				// Bind all 5 compute descriptor sets
				vkCmdBindDescriptorSets(CommandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, ComputeLayout, 0, 5, aComputeSets, 0, nullptr);

				// Dispatch
				if (pCommandData->m_pIndirectBuffer)
				{
					size_t IndirectBufferOffset = 0;
					FGpuBuffer_Vulkan* pIndirectBufferVulkan = FGpuBuffer_Vulkan::Get(pCommandData->m_pIndirectBuffer, IndirectBufferOffset);
					const uint32 Offset = uint32(pCommandData->m_IndirectOffset + IndirectBufferOffset);
					vkCmdDispatchIndirect(CommandBuffer, pIndirectBufferVulkan->GetBuffer(), Offset);
				}
				else
				{
					vkCmdDispatch(CommandBuffer, pCommandData->m_GroupCountX, pCommandData->m_GroupCountY, pCommandData->m_GroupCountZ);
				}
				m_Stat.AddComputeDispatch();

				InsertMemoryBarrier(CommandBuffer, pCommandData->m_BarrierFlags, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
				if (pCommandData->m_BarrierFlags & F_GPU_BARRIER_SAMPLED_IMAGE)
				{
					for (int iTexture = 0; iTexture < F_GPU_MAX_TEXTURE_BINDINGS; iTexture++)
					{
						FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pComputeAttrib->m_pStorageTexturesRW[iTexture]);
						if (pTextureVulkan != nullptr)
							TransitionImageLayout(CommandBuffer, pTextureVulkan, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
					}
				}
				break;
			}
			case F_GPU_COMMAND_END_FRAME:
			{
				m_ResourceManager->ResetFrameBudget();
				FlushDeleteQueue();
				break;
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	AllocateUniformSlot
// Description:	Sub allocate a slice of the frame local uniform buffer
// ----------------------------------------------------------------
uint32 FGpuContext_Vulkan::AllocateUniformSlot(uint32 Size)
{
	LFrameData& rFrameData = m_aFrameData[m_FrameIndex];
	const uint32 Offset = rFrameData.m_UniformOffset;
	rFrameData.m_UniformOffset += Size;
	F_ASSERT_MSG(rFrameData.m_UniformOffset <= F_VULKAN_UNIFORM_BUFFER_SIZE, "Frame local uniform buffer overflow");
	return Offset;
}

// ----------------------------------------------------------------
// Function:	GetResolvedSampler
// Description:	Resolve builtin sampler enum or return explicit sampler
// ----------------------------------------------------------------
FGpuSampler_Vulkan* FGpuContext_Vulkan::GetResolvedSampler(const FGpuBaseAttrib* pAttrib, int iBinding)
{
	const FGpuSampler* pSampler = pAttrib->m_pSamplers[iBinding];
	if (pSampler == nullptr)
		return nullptr;

	if (FGpuBaseAttrib::IsBuiltinSamplerEnum(pSampler))
	{
		const FGpuBuiltinSampler BuiltinSampler = FGpuBaseAttrib::GetBuiltinSamplerEnum(pSampler);
		pSampler = GetBuiltinSampler(BuiltinSampler);
	}

	return static_cast<FGpuSampler_Vulkan*>(const_cast<FGpuSampler*>(pSampler));
}

// ----------------------------------------------------------------
// Function:	RenderGeometry
// Description:	Bind pipeline, descriptors, buffers and issue draw call
// ----------------------------------------------------------------
void FGpuContext_Vulkan::RenderGeometry(VkCommandBuffer CommandBuffer, const FGpuCommand_Geometry* pCommand)
{
	// Skip the draw while the geometry buffers are still queued for creation
	if (!pCommand->m_pGeometry->IsResident())
		return;

	const FGpuGeometry* pGeometry = pCommand->m_pGeometry;
	const FGpuGraphicsAttrib* pAttrib = pCommand->m_pGraphicsAttrib;
	LFrameData& rFrameData = m_aFrameData[m_FrameIndex];

	// Get shader
	const FGpuShader_Vulkan* pShader = m_ShaderRegistry->GetShader(pAttrib->m_Shader.GetHash(), pAttrib->m_ShaderCombination);
	if (pShader == nullptr)
	{
		FLog::Warning("[VulkanDrv] Shader not found (name='%s', combination=%u)", pAttrib->m_Shader.GetDebugString(), pAttrib->m_ShaderCombination);
		return;
	}

	// Get or create pipeline
	VkPipeline GraphicsPipeline = m_PipelineCache.GetOrCreate(pAttrib, pGeometry, pShader, m_aActiveColorFormats, m_nActiveColorAttachments, m_ActiveDepthFormat);
	if (GraphicsPipeline == VK_NULL_HANDLE)
		return;

	// Record pipeline for recording
	if (m_PipelineRecording.m_bRecording)
	{
		int aColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS]{};
		for (int iFormat = 0; iFormat < m_nActiveColorAttachments; iFormat++)
			aColorFormats[iFormat] = int(m_aActiveColorFormats[iFormat]);

		const FGpuPipelineDesc PipelineDesc(*pAttrib, *pGeometry, aColorFormats, m_nActiveColorAttachments, int(m_ActiveDepthFormat));
		m_PipelineRecording.m_Pipelines.Insert(FGpuPipelineKey(PipelineDesc), PipelineDesc);
	}

	vkCmdBindPipeline(CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, GraphicsPipeline);

	const VkPipelineLayout GraphicsLayout = m_PipelineCache.GetGraphicsPipelineLayout();

	// Apply stencil reference
	if (pAttrib->m_bStencil)
		vkCmdSetStencilReference(CommandBuffer, VK_STENCIL_FACE_FRONT_AND_BACK, uint32((pAttrib->m_StencilTestFront >> 4) & 0xFF));

	// Apply scissor rectangle
	if (pAttrib->m_ScissorRect != 0)
	{
		const int MinX = int(pAttrib->m_ScissorRect) & 0x3FFF;
		const int MinY = int(pAttrib->m_ScissorRect >> 14) & 0x3FFF;
		const int MaxX = int(pAttrib->m_ScissorRect >> 28) & 0x3FFF;
		const int MaxY = int(pAttrib->m_ScissorRect >> 42) & 0x3FFF;

		VkRect2D ScissorRect{};
		ScissorRect.offset = { MinX, MinY };
		ScissorRect.extent = { uint32(MaxX - MinX), uint32(MaxY - MinY) };
		vkCmdSetScissor(CommandBuffer, 0, 1, &ScissorRect);
	}

	// Allocate all 5 descriptor sets from the frame local pool
	const VkDescriptorSetLayout aSamplerLayout = m_PipelineCache.GetSamplerSetLayout();
	const VkDescriptorSetLayout aUBOLayout = m_PipelineCache.GetUBOSetLayout();
	const VkDescriptorSetLayout aStorageLayout = m_PipelineCache.GetStorageSetLayout();
	const VkDescriptorSetLayout aSetLayouts[5] = { aSamplerLayout, aUBOLayout, aSamplerLayout, aUBOLayout, aStorageLayout };

	VkDescriptorSet aDescriptorSets[5]{};
	if (!AllocateDescriptorSets(rFrameData, aSetLayouts, aDescriptorSets))
	{
		FLog::Warning("[VulkanDrv] Failed to allocate descriptor sets for draw call");
		return;
	}

	// Set 0: VS combined image samplers
	{
		VkWriteDescriptorSet aWrites[F_GPU_MAX_TEXTURE_BINDINGS]{};
		VkDescriptorImageInfo aImageInfos[F_GPU_MAX_TEXTURE_BINDINGS]{};
		int nWrites = 0;

		if (pShader->m_aSamplerCount[int(FGpuShaderStage::VERTEX)] > 0)
		{
			for (int iTexture = 0; iTexture < F_GPU_MAX_TEXTURE_BINDINGS; iTexture++)
			{
				FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pAttrib->m_pTextures[iTexture]);
				FGpuSampler_Vulkan* pSamplerVulkan = GetResolvedSampler(pAttrib, iTexture);
				if (pTextureVulkan == nullptr || pSamplerVulkan == nullptr)
					continue;

				aImageInfos[nWrites].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				aImageInfos[nWrites].imageView = pTextureVulkan->GetImageView();
				aImageInfos[nWrites].sampler = pSamplerVulkan->GetSampler();

				aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				aWrites[nWrites].dstSet = aDescriptorSets[0];
				aWrites[nWrites].dstBinding = iTexture;
				aWrites[nWrites].descriptorCount = 1;
				aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				aWrites[nWrites].pImageInfo = &aImageInfos[nWrites];
				nWrites++;
			}

			if (nWrites > 0)
				vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
		}
	}

	// Set 1: VS uniform buffers
	{
		VkWriteDescriptorSet aWrites[F_GPU_MAX_CONSTANT_BINDINGS]{};
		VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_CONSTANT_BINDINGS]{};
		int nWrites = 0;

		for (int iConstantBuffer = 0; iConstantBuffer < F_GPU_MAX_CONSTANT_BINDINGS; iConstantBuffer++)
		{
			const FGpuShaderConstants& Constants = pAttrib->m_ShaderConstants[iConstantBuffer];
			if (!Constants.m_pData)
				continue;

			const uint32 AlignedSize = uint32((Constants.m_Size + m_MinUniformBufferOffsetAlignment - 1) & ~(m_MinUniformBufferOffsetAlignment - 1));
			const uint32 SlotOffset = AllocateUniformSlot(AlignedSize);

			FMemory::Copy(rFrameData.m_pUniformData + SlotOffset, Constants.m_pData, Constants.m_Size);

			aBufferInfos[nWrites].buffer = rFrameData.m_UniformBuffer;
			aBufferInfos[nWrites].offset = SlotOffset;
			aBufferInfos[nWrites].range = Constants.m_Size;

			aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			aWrites[nWrites].dstSet = aDescriptorSets[1];
			aWrites[nWrites].dstBinding = iConstantBuffer;
			aWrites[nWrites].descriptorCount = 1;
			aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
			nWrites++;
		}

		if (nWrites > 0)
			vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
	}

	// Set 2: FS combined image samplers
	{
		VkWriteDescriptorSet aWrites[F_GPU_MAX_TEXTURE_BINDINGS]{};
		VkDescriptorImageInfo aImageInfos[F_GPU_MAX_TEXTURE_BINDINGS]{};
		int nWrites = 0;

		for (int iTexture = 0; iTexture < F_GPU_MAX_TEXTURE_BINDINGS; iTexture++)
		{
			FGpuTexture_Vulkan* pTextureVulkan = FGpuTexture_Vulkan::Get(pAttrib->m_pTextures[iTexture]);
			FGpuSampler_Vulkan* pSamplerVulkan = GetResolvedSampler(pAttrib, iTexture);
			if (pTextureVulkan == nullptr || pSamplerVulkan == nullptr)
				continue;

			aImageInfos[nWrites].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			aImageInfos[nWrites].imageView = pTextureVulkan->GetImageView();
			aImageInfos[nWrites].sampler = pSamplerVulkan->GetSampler();

			aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			aWrites[nWrites].dstSet = aDescriptorSets[2];
			aWrites[nWrites].dstBinding = iTexture;
			aWrites[nWrites].descriptorCount = 1;
			aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			aWrites[nWrites].pImageInfo = &aImageInfos[nWrites];
			nWrites++;
		}

		if (nWrites > 0)
			vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
	}

	// Set 3: FS uniform buffers
	{
		VkWriteDescriptorSet aWrites[F_GPU_MAX_CONSTANT_BINDINGS]{};
		VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_CONSTANT_BINDINGS]{};
		int nWrites = 0;

		for (int iConstantBuffer = 0; iConstantBuffer < F_GPU_MAX_CONSTANT_BINDINGS; iConstantBuffer++)
		{
			const FGpuShaderConstants& Constants = pAttrib->m_ShaderConstants[iConstantBuffer];
			if (!Constants.m_pData)
				continue;

			const uint32 AlignedSize = uint32((Constants.m_Size + m_MinUniformBufferOffsetAlignment - 1) & ~(m_MinUniformBufferOffsetAlignment - 1));
			const uint32 SlotOffset = AllocateUniformSlot(AlignedSize);

			FMemory::Copy(rFrameData.m_pUniformData + SlotOffset, Constants.m_pData, Constants.m_Size);

			aBufferInfos[nWrites].buffer = rFrameData.m_UniformBuffer;
			aBufferInfos[nWrites].offset = SlotOffset;
			aBufferInfos[nWrites].range = Constants.m_Size;

			aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			aWrites[nWrites].dstSet = aDescriptorSets[3];
			aWrites[nWrites].dstBinding = iConstantBuffer;
			aWrites[nWrites].descriptorCount = 1;
			aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
			nWrites++;
		}

		if (nWrites > 0)
			vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
	}

	// Set 4: graphics storage buffers
	{
		VkWriteDescriptorSet aWrites[F_GPU_MAX_STORAGE_BINDINGS]{};
		VkDescriptorBufferInfo aBufferInfos[F_GPU_MAX_STORAGE_BINDINGS]{};
		int nWrites = 0;

		for (int iBuffer = 0; iBuffer < F_GPU_MAX_STORAGE_BINDINGS; iBuffer++)
		{
			FGpuBuffer* pBuffer = pAttrib->m_pStorageBuffers[iBuffer];
			if (pBuffer == nullptr)
				continue;

			size_t BufferOffset = 0;
			FGpuBuffer_Vulkan* pBufferVulkan = FGpuBuffer_Vulkan::Get(pBuffer, BufferOffset);

			aBufferInfos[nWrites].buffer = pBufferVulkan->GetBuffer();
			aBufferInfos[nWrites].offset = BufferOffset;
			aBufferInfos[nWrites].range = VK_WHOLE_SIZE;

			aWrites[nWrites].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			aWrites[nWrites].dstSet = aDescriptorSets[4];
			aWrites[nWrites].dstBinding = iBuffer;
			aWrites[nWrites].descriptorCount = 1;
			aWrites[nWrites].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			aWrites[nWrites].pBufferInfo = &aBufferInfos[nWrites];
			nWrites++;
		}

		if (nWrites > 0)
			vkUpdateDescriptorSets(m_Device, nWrites, aWrites, 0, nullptr);
	}

	// Bind all 5 descriptor sets in one call
	vkCmdBindDescriptorSets(CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, GraphicsLayout, 0, 5, aDescriptorSets, 0, nullptr);

	// Bind vertex buffer
	size_t VertexBufferOffset = 0;
	FGpuBuffer_Vulkan* pVertexBufferVulkan = FGpuBuffer_Vulkan::Get(pGeometry->GetVertexBuffer(), VertexBufferOffset);
	const VkDeviceSize VertexOffset = VertexBufferOffset;
	VkBuffer VertexBuffer = pVertexBufferVulkan->GetBuffer();
	vkCmdBindVertexBuffers(CommandBuffer, 0, 1, &VertexBuffer, &VertexOffset);

	// Bind index buffer if present
	if (pGeometry->GetIndexBuffer())
	{
		size_t IndexBufferOffset = 0;
		FGpuBuffer_Vulkan* pIndexBufferVulkan = FGpuBuffer_Vulkan::Get(pGeometry->GetIndexBuffer(), IndexBufferOffset);
		const VkIndexType IndexType = pGeometry->GetIndexType() == F_GPU_DATATYPE_UINT32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
		vkCmdBindIndexBuffer(CommandBuffer, pIndexBufferVulkan->GetBuffer(), IndexBufferOffset, IndexType);
	}

	// Draw
	if (pCommand->m_pIndirectBuffer)
	{
		size_t IndirectBufferOffset = 0;
		FGpuBuffer_Vulkan* pIndirectBufferVulkan = FGpuBuffer_Vulkan::Get(pCommand->m_pIndirectBuffer, IndirectBufferOffset);
		const uint32 IndirectOffset = uint32(pCommand->m_IndirectOffset + IndirectBufferOffset);

		if (pGeometry->GetIndexBuffer())
			vkCmdDrawIndexedIndirect(CommandBuffer, pIndirectBufferVulkan->GetBuffer(), IndirectOffset, pCommand->m_nDrawCount, sizeof(VkDrawIndexedIndirectCommand));
		else
			vkCmdDrawIndirect(CommandBuffer, pIndirectBufferVulkan->GetBuffer(), IndirectOffset, pCommand->m_nDrawCount, sizeof(VkDrawIndirectCommand));
	}
	else if (pGeometry->GetIndexBuffer())
	{
		vkCmdDrawIndexed(CommandBuffer, pGeometry->GetCount(), pCommand->m_nInstances, pGeometry->GetFirst(), 0, pCommand->m_iFirstInstance);
	}
	else
	{
		vkCmdDraw(CommandBuffer, pGeometry->GetCount(), pCommand->m_nInstances, pGeometry->GetFirst(), pCommand->m_iFirstInstance);
	}

	m_Stat.AddGeometryCommand();
}

// ----------------------------------------------------------------
// Function:	CreateBuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer* FGpuContext_Vulkan::CreateBuffer(const FGpuBufferDesc& Desc)
{
	if (Desc.m_CreateMode == FGpuResourceCreateMode::QUEUED && FGpuResourceManager::CanQueue(Desc))
		return m_ResourceManager->CreateBuffer(Desc);

	FGpuBuffer_Vulkan* pBuffer = new FGpuBuffer_Vulkan(this, Desc);

	if (Desc.m_pData)
		GetTransferManager()->UploadBufferData(pBuffer, Desc.m_pData, Desc.m_Size, 0, false);

	if (Desc.m_bFreeData && Desc.m_pData)
		delete[] static_cast<const uint8*>(Desc.m_pData);

	return pBuffer;
}

// ----------------------------------------------------------------
// Function:	CreateTransferBuffer
// Description:	N/A
// ----------------------------------------------------------------
FGpuTransferBuffer* FGpuContext_Vulkan::CreateTransferBuffer(const FGpuTransferBufferDesc& Desc)
{
	return new FGpuTransferBuffer_Vulkan(this, Desc);
}

// ----------------------------------------------------------------
// Function:	CreateTexture
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture* FGpuContext_Vulkan::CreateTexture(const FGpuTextureDesc& Desc)
{
	if (Desc.m_CreateMode == FGpuResourceCreateMode::QUEUED && FGpuResourceManager::CanQueue(Desc))
		return m_ResourceManager->CreateTexture(Desc);

	F_ASSERT(Desc.Validate());
	FGpuTexture_Vulkan* pTexture = new FGpuTexture_Vulkan(this, Desc);

	if (Desc.m_bFreeData)
	{
		for (int iMip = 0; iMip < F_GPU_MAX_MIP_LEVELS; iMip++)
			delete[] static_cast<const uint8*>(Desc.m_aData[iMip]);
	}

	if (!pTexture->IsValid())
	{
		delete pTexture;
		return nullptr;
	}

	if (pTexture->HasPendingUploads())
		static_cast<FGpuTransferManager_Vulkan&>(*m_TransferManager).RegisterPendingTexture(pTexture);

	return pTexture;
}

// ----------------------------------------------------------------
// Function:	CreateSampler
// Description:	N/A
// ----------------------------------------------------------------
FGpuSampler* FGpuContext_Vulkan::CreateSampler(const FGpuSamplerDesc& Desc)
{
	return new FGpuSampler_Vulkan(this, Desc);
}

// ----------------------------------------------------------------
// Function:	Delete
// Description:	Enqueue a resource for deletion once no longer in use
// ----------------------------------------------------------------
void FGpuContext_Vulkan::Delete(FGpuResource* pResource)
{
	if (!F_VERIFY_MSG(m_ResourceManager != nullptr, "GPU resource released after context destruction"))
		return;

	m_ResourceManager->EnqueueDelete(pResource, GetLastSubmittedId() + 1 + F_VULKAN_FRAMES_IN_FLIGHT);
}

// ----------------------------------------------------------------
// Function:	FlushDeleteQueue
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::FlushDeleteQueue()
{
	m_ResourceManager->FlushDeleteQueue(GetLastCompletedId(), F_VULKAN_RESOURCE_DELETE_CONFIG);
}

// ----------------------------------------------------------------
// Function:	EnqueueStagingRelease
// Description:	Schedule a staging buffer for release after current frame completes
// ----------------------------------------------------------------
void FGpuContext_Vulkan::EnqueueStagingRelease(VkBuffer Buffer, const FGpuAllocation& Allocation)
{
	LFrameData& rFrameData = m_aFrameData[m_FrameIndex];
	FGpuStagingRelease_Vulkan Release{};
	Release.m_Buffer = Buffer;
	Release.m_Allocation = Allocation;
	rFrameData.m_StagingReleases.PushBack(Release);
}

// ----------------------------------------------------------------
// Function:	SetDeviceLost
// Description:	Mark the device as lost and stop all GPU work, logs once with the call that reported it
// ----------------------------------------------------------------
void FGpuContext_Vulkan::SetDeviceLost(const char* pCall)
{
	if (!m_bDeviceLost.exchange(true, std::memory_order_acq_rel))
		FLog::Error("[VulkanDrv] Device lost in %s, rendering stopped", pCall);
}

// ----------------------------------------------------------------
// Function:	StartPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::StartPipelineRecord()
{
	m_PipelineRecording.m_bRecording = true;
}

// ----------------------------------------------------------------
// Function:	StopPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineRecord FGpuContext_Vulkan::StopPipelineRecord()
{
	m_PipelineRecording.m_bRecording = false;

	if (m_PipelineRecording.m_Pipelines.GetNum() == 0)
		return FGpuPipelineRecord(this);

	FArray<FGpuPipelineDesc> Descs;
	Descs.Reserve(m_PipelineRecording.m_Pipelines.GetNum());
	for (auto Iterator = m_PipelineRecording.m_Pipelines.GetIterator(); Iterator.IsValid(); ++Iterator)
		Descs.PushBack(*Iterator);

	m_PipelineRecording.m_SourceRecord = FGpuPipelineRecord(this, FMove(Descs));

	return m_PipelineRecording.m_SourceRecord;
}

// ----------------------------------------------------------------
// Function:	LoadPipelineCache
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::LoadPipelineCache()
{
	const FString Filename = GetPipelineCacheFilename();

	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Filename);
	if (!Reader.IsValid())
		return;

	FGpuPipelineCacheFile PipelineCache(this);
	const bool bRead = PipelineCache.Read(*Reader);

	// Closed before any delete below, a file cannot be removed while a handle to it is open
	Reader.Reset();

	// Cache written by another build is expected here, it is discarded and rebuilt rather than reported
	if (!bRead)
	{
		FLog::Info("[VulkanDrv] Pipeline cache unused, it was not written by this build");
		FVirtualFileSystem::DeleteFile(Filename);
		return;
	}

	if (PipelineCache.IsStale(m_PipelineRecording.m_SourceRecord))
	{
		FLog::Warning("[VulkanDrv] The pipeline cache was built for another pipeline record, rebuilding it");
		return;
	}

	const FArray<uint8>& PipelineData = PipelineCache.GetPipelineData();
	const bool bImported = m_PipelineCache.ImportData(PipelineData);
	FLog::Info("[VulkanDrv] Pipeline cache %s", bImported ? "used" : "unused");

	if (bImported)
	{
		// Only a payload the driver took is remembered, so a run that rebuilds from scratch always writes at exit
		m_PipelineRecording.m_LoadedPipelineDataHash = FHash64(PipelineData.GetPtr(), size_t(PipelineData.GetNum()));

		// Import proves the stored stamp matches this record, so recording a different one forces a rewrite
		m_PipelineRecording.m_LoadedRecordHash = m_PipelineRecording.m_SourceRecord.GetHash();
	}
	else
	{
		// Cache the driver rejected is removed and the next save writes a fresh one
		FVirtualFileSystem::DeleteFile(Filename);
	}
}

// ----------------------------------------------------------------
// Function:	SavePipelineCache
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::SavePipelineCache()
{
	// Without a record there is nothing to stamp the cache with and an unstamped cache would never be admitted
	if (m_PipelineRecording.m_SourceRecord.IsEmpty())
		return;

	FArray<uint8> PipelineData;
	m_PipelineCache.ExportData(PipelineData);
	if (PipelineData.IsEmpty())
		return;

	// Driver adds nothing on a fully warm run, so the file is left alone unless the payload or the payload stamp changed
	const uint64 PipelineDataHash = FHash64(PipelineData.GetPtr(), size_t(PipelineData.GetNum()));
	const uint64 RecordHash = m_PipelineRecording.m_SourceRecord.GetHash();
	if (PipelineDataHash == m_PipelineRecording.m_LoadedPipelineDataHash && RecordHash == m_PipelineRecording.m_LoadedRecordHash)
		return;

	const FString Filename = GetPipelineCacheFilename();
	const FGpuPipelineCacheFile PipelineCache(this, m_PipelineRecording.m_SourceRecord, FMove(PipelineData));

	FUniquePtr<FWriter> Writer = FVirtualFileSystem::OpenWrite(Filename);
	if (Writer.IsValid() && PipelineCache.Write(*Writer))
	{
		FLog::Info("[VulkanDrv] Wrote pipeline cache '%s'", Filename.GetPtr());
	}
	else
	{
		FLog::Error("[VulkanDrv] Failed to write pipeline cache '%s'", Filename.GetPtr());
		Writer.Reset();
		FVirtualFileSystem::DeleteFile(Filename);
	}
}

// ----------------------------------------------------------------
// Function:	GetPipelineCacheFilename
// Description:	N/A
// ----------------------------------------------------------------
FString FGpuContext_Vulkan::GetPipelineCacheFilename() const
{
	return FStringFormat("save:/cache/%s.upipelinecache", GetInfo().m_ShortName.GetPtr());
}

// ----------------------------------------------------------------
// Function:	ReplayPipelines
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_Vulkan::ReplayPipelines(const FGpuPipelineRecord& Record)
{
	const FArray<FGpuPipelineDesc>& Descs = Record.GetRecordedGraphicsDescs();

	m_PipelineRecording.m_SourceRecord = Record;

	LoadPipelineCache();

	int nBuilt = 0;
	for (const FGpuPipelineDesc& Desc : Descs)
	{
		const FGpuShader_Vulkan* pShader = m_ShaderRegistry->GetShader(Desc.m_Shader.GetHash(), Desc.m_ShaderCombination);
		if (pShader != nullptr)
		{
			if (m_PipelineCache.GetOrCreate(Desc, pShader) != VK_NULL_HANDLE)
				nBuilt++;

			m_PipelineRecording.m_Pipelines.Insert(FGpuPipelineKey(Desc), Desc);
		}
	}

	FLog::Info("[VulkanDrv] Built %d of %d recorded pipelines", nBuilt, Descs.GetNum());
}
