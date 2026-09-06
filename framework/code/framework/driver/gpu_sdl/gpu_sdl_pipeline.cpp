// ----------------------------------------------------------------
// File: gpu_sdl_pipeline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/gpu/gpu_pipeline_util.h>
#include "gpu_sdl_context.h"
#include "gpu_sdl_pipeline.h"
#include "gpu_sdl_translation.h"

#ifdef F_WITH_SDL_SHADERCROSS
#	include <SDL3_shadercross/SDL_shadercross.h>
#endif

// ----------------------------------------------------------------
// Function:	~FGpuPipelineCache_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineCache_SDL::~FGpuPipelineCache_SDL()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuPipelineCache_SDL::Create(SDL_GPUDevice* pDevice)
{
	m_pSDLDevice = pDevice;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuPipelineCache_SDL::Destroy()
{
	ClearPipelines();
	m_pSDLDevice = nullptr;
}

// ----------------------------------------------------------------
// Function:	ClearPipelines
// Description:	Release the cached pipelines only, the device stays usable
// ----------------------------------------------------------------
void FGpuPipelineCache_SDL::ClearPipelines()
{
	for (auto It = m_Pipelines.GetIterator(); It.IsValid(); ++It)
	{
		if (*It)
			SDL_ReleaseGPUGraphicsPipeline(m_pSDLDevice, *It);
	}

	m_Pipelines.Clear();
}

// ----------------------------------------------------------------
// Function:	GetOrCreate
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUGraphicsPipeline* FGpuPipelineCache_SDL::GetOrCreate(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, const SDL_GPUTextureFormat* pColorFormats, int nColorFormats, SDL_GPUTextureFormat DepthFormat)
{
	int aColorFormats[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	for (int i = 0; i < nColorFormats; i++)
		aColorFormats[i] = int(pColorFormats[i]);
	const FGpuPipelineDesc Desc(*pAttrib, *pGeometry, aColorFormats, nColorFormats, int(DepthFormat));
	return GetOrCreate(Desc, pShader);
}

// ----------------------------------------------------------------
// Function:	GetOrCreate (from FGpuPipelineDesc)
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUGraphicsPipeline* FGpuPipelineCache_SDL::GetOrCreate(const FGpuPipelineDesc& Desc, const FGpuShader_SDL* pShader)
{
	const FGpuPipelineKey Key(Desc);
	const auto It = m_Pipelines.Find(Key);
	if (It.IsValid())
		return *It;

	SDL_GPUGraphicsPipeline* pPipeline = BuildPipeline(Desc, pShader);
	if (pPipeline)
		m_Pipelines[Key] = pPipeline;

	return pPipeline;
}

// ----------------------------------------------------------------
// Function:	BuildPipeline
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUGraphicsPipeline* FGpuPipelineCache_SDL::BuildPipeline(const FGpuPipelineDesc& Desc, const FGpuShader_SDL* pShader)
{
	const SDL_GPUTextureFormat DepthFormat = SDL_GPUTextureFormat(Desc.m_DepthFormat);

	// Vertex input
	SDL_GPUVertexAttribute aAttributes[F_GPU_MAX_VERTEX_ATTRIBS]{};
	int nVertexAttribs = 0;
	for (int i = 0; i < F_GPU_MAX_VERTEX_ATTRIBS; i++)
	{
		const FGpuGeometry::LVertexAttrib& VA = Desc.m_VertexAttribs[i];
		if (!VA.m_bDeclared)
			continue;

		aAttributes[nVertexAttribs].location = i;
		aAttributes[nVertexAttribs].buffer_slot = 0;
		aAttributes[nVertexAttribs].format = FGpuTranslation_SDL::ToVertexElementFormat(FGpuDataType(VA.m_DataType), VA.m_nComponents, bool(VA.m_bNormalize));
		aAttributes[nVertexAttribs].offset = VA.m_Offset;
		nVertexAttribs++;
	}

	SDL_GPUVertexBufferDescription VBDesc{};
	VBDesc.slot = 0;
	VBDesc.pitch = Desc.m_Stride;
	VBDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
	VBDesc.instance_step_rate = 0;

	SDL_GPUVertexInputState VertexInputState{};
	VertexInputState.vertex_buffer_descriptions = &VBDesc;
	VertexInputState.num_vertex_buffers = 1;
	VertexInputState.vertex_attributes = aAttributes;
	VertexInputState.num_vertex_attributes = nVertexAttribs;

	// Rasterizer
	SDL_GPURasterizerState RastState{};
	RastState.fill_mode = Desc.m_RasterMode == F_GPU_RASTERMODE_WIRE ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL;
	RastState.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
	RastState.enable_depth_clip = true;

	switch (FGpuCullMode(Desc.m_FaceCull))
	{
		case F_GPU_CULL_NONE:
			RastState.cull_mode = SDL_GPU_CULLMODE_NONE;
			break;
		case F_GPU_CULL_BACK:
			RastState.cull_mode = SDL_GPU_CULLMODE_BACK;
			break;
		case F_GPU_CULL_FRONT:
			RastState.cull_mode = SDL_GPU_CULLMODE_FRONT;
			break;
	}

	if (Desc.m_DepthOffset != 0)
	{
		RastState.enable_depth_bias = true;
		RastState.depth_bias_slope_factor = fp32(Desc.m_DepthOffset >> 8);
		RastState.depth_bias_constant_factor = fp32(Desc.m_DepthOffset & 0xFF);
		RastState.depth_bias_clamp = 0.0f;
	}

	// Depth/stencil
	SDL_GPUDepthStencilState DSState{};
	const bool bHasDepth = DepthFormat != SDL_GPU_TEXTUREFORMAT_INVALID;
	DSState.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
	if (bHasDepth)
	{
		DSState.enable_depth_test = Desc.m_ZTest != F_GPU_TEST_ALWAYS;
		DSState.enable_depth_write = Desc.m_bWriteZ;
		DSState.compare_op = FGpuTranslation_SDL::ToCompareOp(Desc.m_ZTest);

		if (Desc.m_bStencil)
		{
			DSState.enable_stencil_test = true;
			DSState.front_stencil_state.fail_op = FGpuTranslation_SDL::ToStencilOp(Desc.m_StencilOpFront & 0xF);
			DSState.front_stencil_state.depth_fail_op = FGpuTranslation_SDL::ToStencilOp((Desc.m_StencilOpFront >> 4) & 0xF);
			DSState.front_stencil_state.pass_op = FGpuTranslation_SDL::ToStencilOp((Desc.m_StencilOpFront >> 8) & 0xF);
			DSState.front_stencil_state.compare_op = FGpuTranslation_SDL::ToCompareOp(Desc.m_StencilTestFront & 0xF);
			DSState.back_stencil_state.fail_op = FGpuTranslation_SDL::ToStencilOp(Desc.m_StencilOpBack & 0xF);
			DSState.back_stencil_state.depth_fail_op = FGpuTranslation_SDL::ToStencilOp((Desc.m_StencilOpBack >> 4) & 0xF);
			DSState.back_stencil_state.pass_op = FGpuTranslation_SDL::ToStencilOp((Desc.m_StencilOpBack >> 8) & 0xF);
			DSState.back_stencil_state.compare_op = FGpuTranslation_SDL::ToCompareOp(Desc.m_StencilTestBack & 0xF);
			DSState.compare_mask = uint8((Desc.m_StencilTestFront >> 12) & 0xFF);
			DSState.write_mask = uint8(Desc.m_StencilMask);
		}
	}

	// Color targets
	const SDL_GPUColorTargetBlendState BlendState = FGpuTranslation_SDL::ToBlendMode(FGpuBlendMode(Desc.m_BlendMode));
	const uint8 ColorWriteMask = Desc.m_bWriteColor ? 0xF : 0x0;
	SDL_GPUColorTargetDescription aColorTargets[F_GPU_MAX_COLOR_ATTACHMENTS]{};
	const int nColorTargets = int(Desc.m_nColorAttachments);
	for (int i = 0; i < nColorTargets; i++)
	{
		aColorTargets[i].format = SDL_GPUTextureFormat(Desc.m_aColorFormats[i]);
		aColorTargets[i].blend_state = BlendState;
		aColorTargets[i].blend_state.color_write_mask = ColorWriteMask;
	}

	// Target info
	SDL_GPUGraphicsPipelineTargetInfo TargetInfo{};
	TargetInfo.color_target_descriptions = aColorTargets;
	TargetInfo.num_color_targets = uint32(nColorTargets);
	TargetInfo.depth_stencil_format = DepthFormat;
	TargetInfo.has_depth_stencil_target = bHasDepth;

	// Assemble pipeline
	SDL_GPUGraphicsPipelineCreateInfo PipelineInfo{};
	PipelineInfo.vertex_shader = pShader->m_aStage[int(FGpuShaderStage::VERTEX)];
	PipelineInfo.fragment_shader = pShader->m_aStage[int(FGpuShaderStage::FRAGMENT)];
	PipelineInfo.vertex_input_state = VertexInputState;
	PipelineInfo.primitive_type = FGpuTranslation_SDL::ToPrimitive(Desc.m_Primitive);
	PipelineInfo.rasterizer_state = RastState;
	PipelineInfo.multisample_state = {};
	PipelineInfo.depth_stencil_state = DSState;
	PipelineInfo.target_info = TargetInfo;

	SDL_GPUGraphicsPipeline* pPipeline = SDL_CreateGPUGraphicsPipeline(m_pSDLDevice, &PipelineInfo);
	if (pPipeline == nullptr)
		FLog::Error("[SDLGpuDrv] SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());

	return pPipeline;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	~FGpuComputePipelineCache_SDL
// Description:	N/A
// ----------------------------------------------------------------
FGpuComputePipelineCache_SDL::~FGpuComputePipelineCache_SDL()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputePipelineCache_SDL::Create(SDL_GPUDevice* pDevice)
{
	m_pSDLDevice = pDevice;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuComputePipelineCache_SDL::Destroy()
{
	ClearPipelines();
	m_pSDLDevice = nullptr;
}

// ----------------------------------------------------------------
// Function:	ClearPipelines
// Description:	Release the cached pipelines only, the device stays usable
// ----------------------------------------------------------------
void FGpuComputePipelineCache_SDL::ClearPipelines()
{
	for (auto It = m_Pipelines.GetIterator(); It.IsValid(); ++It)
	{
		if (*It)
			SDL_ReleaseGPUComputePipeline(m_pSDLDevice, *It);
	}

	m_Pipelines.Clear();
}

// ----------------------------------------------------------------
// Function:	GetOrCreate
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUComputePipeline* FGpuComputePipelineCache_SDL::GetOrCreate(uint32 NameHash, uint32 Combination, const FGpuShaderRegistry_SDL& Registry)
{
	const auto Key = FGpuShaderBinary::GetUniqueKey(NameHash, Combination);
	const auto It = m_Pipelines.Find(Key);
	if (It.IsValid())
		return *It;

	const auto* pData = Registry.GetComputeShader(NameHash, Combination);
	if (pData == nullptr)
		return nullptr;

	// TODO: Readonly storage buffers are not supported by the SDL compute backend
	SDL_GPUComputePipelineCreateInfo ComputePipelineInfo{};
	ComputePipelineInfo.code_size = pData->m_ByteCode.GetNum();
	ComputePipelineInfo.code = pData->m_ByteCode.GetPtr();
	ComputePipelineInfo.entrypoint = "main";
	ComputePipelineInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
	ComputePipelineInfo.num_samplers = pData->m_Reflection.m_nSamplers;
	ComputePipelineInfo.num_readonly_storage_textures = 0;
	ComputePipelineInfo.num_readonly_storage_buffers = 0;
	ComputePipelineInfo.num_readwrite_storage_textures = pData->m_Reflection.m_nStorageTextures;
	ComputePipelineInfo.num_readwrite_storage_buffers = pData->m_Reflection.m_nStorageBuffers;
	ComputePipelineInfo.num_uniform_buffers = pData->m_Reflection.m_nUniformBuffers;
	ComputePipelineInfo.threadcount_x = pData->m_Reflection.m_LocalSizeX;
	ComputePipelineInfo.threadcount_y = pData->m_Reflection.m_LocalSizeY;
	ComputePipelineInfo.threadcount_z = pData->m_Reflection.m_LocalSizeZ;

	SDL_GPUComputePipeline* pPipeline = nullptr;
#ifdef F_WITH_SDL_SHADERCROSS
	if (SDL_strcmp(SDL_GetGPUDeviceDriver(m_pSDLDevice), "vulkan") != 0)
	{
		SDL_ShaderCross_SPIRV_Info SpirvInfo{};
		SpirvInfo.bytecode = pData->m_ByteCode.GetPtr();
		SpirvInfo.bytecode_size = pData->m_ByteCode.GetNum();
		SpirvInfo.entrypoint = "main";
		SpirvInfo.shader_stage = SDL_SHADERCROSS_SHADERSTAGE_COMPUTE;

		// TODO: Readonly storage buffers are not supported by the SDL compute backend
		SDL_ShaderCross_ComputePipelineMetadata Metadata{};
		Metadata.num_samplers = pData->m_Reflection.m_nSamplers;
		Metadata.num_readonly_storage_textures = 0;
		Metadata.num_readonly_storage_buffers = 0;
		Metadata.num_readwrite_storage_textures = pData->m_Reflection.m_nStorageTextures;
		Metadata.num_readwrite_storage_buffers = pData->m_Reflection.m_nStorageBuffers;
		Metadata.num_uniform_buffers = pData->m_Reflection.m_nUniformBuffers;
		Metadata.threadcount_x = pData->m_Reflection.m_LocalSizeX;
		Metadata.threadcount_y = pData->m_Reflection.m_LocalSizeY;
		Metadata.threadcount_z = pData->m_Reflection.m_LocalSizeZ;

		pPipeline = SDL_ShaderCross_CompileComputePipelineFromSPIRV(m_pSDLDevice, &SpirvInfo, &Metadata, 0);
	}
	else
#endif
	{
		pPipeline = SDL_CreateGPUComputePipeline(m_pSDLDevice, &ComputePipelineInfo);
	}

	if (pPipeline == nullptr)
	{
		FLog::Error("[SDLGpuDrv] SDL_CreateGPUComputePipeline failed: %s", SDL_GetError());
		return nullptr;
	}

	m_Pipelines[Key] = pPipeline;
	return pPipeline;
}
