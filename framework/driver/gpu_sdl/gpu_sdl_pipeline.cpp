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
	for (auto It = m_Pipelines.GetIterator(); It.IsValid(); ++It)
	{
		if (*It)
			SDL_ReleaseGPUGraphicsPipeline(m_pSDLDevice, *It);
	}

	m_Pipelines.Clear();
	m_pSDLDevice = nullptr;
}

// ----------------------------------------------------------------
// Function:	FGpuPipelineKey
// Description:	Pack shader identity and render state into a pipeline cache key
// ----------------------------------------------------------------
FGpuPipelineKey::FGpuPipelineKey(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, int ColorFormat, int DepthFormat)
{
	m_ShaderKey = FGpuShaderBinary::GetUniqueKey(pAttrib->m_Program.GetHash(), int(pAttrib->m_ProgramCombination));
	m_StateKey = FGpuPipelineUtil::GetStateKey(*pAttrib, *pGeometry, ColorFormat, DepthFormat);
}

// ----------------------------------------------------------------
// Function:	GetOrCreate
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUGraphicsPipeline* FGpuPipelineCache_SDL::GetOrCreate(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, SDL_GPUTextureFormat ColorFormat, SDL_GPUTextureFormat DepthFormat)
{
	const FGpuPipelineKey Key(pAttrib, pGeometry, int(ColorFormat), int(DepthFormat));
	const auto It = m_Pipelines.Find(Key);
	if (It.IsValid())
		return *It;

	SDL_GPUGraphicsPipeline* pPipeline = BuildPipeline(pAttrib, pGeometry, pShader, ColorFormat, DepthFormat);
	if (pPipeline)
		m_Pipelines[Key] = pPipeline;

	return pPipeline;
}

// ----------------------------------------------------------------
// Function:	BuildPipeline
// Description:	N/A
// ----------------------------------------------------------------
SDL_GPUGraphicsPipeline* FGpuPipelineCache_SDL::BuildPipeline(const FGpuAttrib* pAttrib, const FGpuGeometry* pGeometry, const FGpuShader_SDL* pShader, SDL_GPUTextureFormat ColorFormat, SDL_GPUTextureFormat DepthFormat)
{
	// Vertex input
	SDL_GPUVertexAttribute aAttributes[F_GPU_MAX_VERTEX_ATTRIBS]{};
	int nVertexAttribs = 0;
	for (int i = 0; i < F_GPU_MAX_VERTEX_ATTRIBS; i++)
	{
		const FGpuGeometry::LVertexAttrib& VA = pGeometry->GetVertexAttrib(i);
		if (!VA.m_bDeclared)
			continue;

		aAttributes[nVertexAttribs].location = FTruncateCast<uint32>(i);
		aAttributes[nVertexAttribs].buffer_slot = 0;
		aAttributes[nVertexAttribs].format = FGpuTranslation_SDL::ToVertexElementFormat(FGpuDataType(VA.m_DataType), VA.m_nComponents, bool(VA.m_bNormalize));
		aAttributes[nVertexAttribs].offset = VA.m_Offset;
		nVertexAttribs++;
	}

	SDL_GPUVertexBufferDescription VBDesc{};
	VBDesc.slot = 0;
	VBDesc.pitch = pGeometry->GetStride();
	VBDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
	VBDesc.instance_step_rate = 0;

	SDL_GPUVertexInputState VertexInputState{};
	VertexInputState.vertex_buffer_descriptions = &VBDesc;
	VertexInputState.num_vertex_buffers = 1;
	VertexInputState.vertex_attributes = aAttributes;
	VertexInputState.num_vertex_attributes = FTruncateCast<uint32>(nVertexAttribs);

	// Rasterizer
	SDL_GPURasterizerState RastState{};
	RastState.fill_mode = pAttrib->m_RasterMode == F_GPU_RASTERMODE_WIRE ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL;

	switch (FGpuCullMode(pAttrib->m_FaceCull))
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

	RastState.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
	RastState.enable_depth_bias = false;

	// Depth/stencil
	SDL_GPUDepthStencilState DSState{};
	const bool bHasDepth = DepthFormat != SDL_GPU_TEXTUREFORMAT_INVALID;
	DSState.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
	if (bHasDepth)
	{
		DSState.enable_depth_test = pAttrib->m_ZTest != F_GPU_TEST_ALWAYS;
		DSState.enable_depth_write = bool(pAttrib->m_bWriteZ);
		DSState.compare_op = FGpuTranslation_SDL::ToCompareOp(pAttrib->m_ZTest);

		if (pAttrib->m_bStencil)
		{
			DSState.enable_stencil_test = true;
			DSState.front_stencil_state.fail_op = FGpuTranslation_SDL::ToStencilOp(pAttrib->m_StencilOpFront & 0xF);
			DSState.front_stencil_state.depth_fail_op = FGpuTranslation_SDL::ToStencilOp((pAttrib->m_StencilOpFront >> 4) & 0xF);
			DSState.front_stencil_state.pass_op = FGpuTranslation_SDL::ToStencilOp((pAttrib->m_StencilOpFront >> 8) & 0xF);
			DSState.front_stencil_state.compare_op = FGpuTranslation_SDL::ToCompareOp(pAttrib->m_StencilTestFront & 0xF);
			DSState.back_stencil_state.fail_op = FGpuTranslation_SDL::ToStencilOp(pAttrib->m_StencilOpBack & 0xF);
			DSState.back_stencil_state.depth_fail_op = FGpuTranslation_SDL::ToStencilOp((pAttrib->m_StencilOpBack >> 4) & 0xF);
			DSState.back_stencil_state.pass_op = FGpuTranslation_SDL::ToStencilOp((pAttrib->m_StencilOpBack >> 8) & 0xF);
			DSState.back_stencil_state.compare_op = FGpuTranslation_SDL::ToCompareOp(pAttrib->m_StencilTestBack & 0xF);
			DSState.compare_mask = uint8((pAttrib->m_StencilTestFront >> 12) & 0xFF);
			DSState.write_mask = uint8(pAttrib->m_StencilMask);
		}
	}

	// Color target
	SDL_GPUColorTargetDescription aColorTargets[1]{};
	aColorTargets[0].format = ColorFormat;
	aColorTargets[0].blend_state = FGpuTranslation_SDL::ToBlendMode(FGpuBlendMode(pAttrib->m_BlendMode));
	aColorTargets[0].blend_state.color_write_mask = pAttrib->m_bWriteColor ? 0xF : 0x0;

	// Target info
	SDL_GPUGraphicsPipelineTargetInfo TargetInfo{};
	TargetInfo.color_target_descriptions = aColorTargets;
	TargetInfo.num_color_targets = (ColorFormat != SDL_GPU_TEXTUREFORMAT_INVALID) ? 1 : 0;
	TargetInfo.depth_stencil_format = DepthFormat;
	TargetInfo.has_depth_stencil_target = bHasDepth;

	// Assemble pipeline
	SDL_GPUGraphicsPipelineCreateInfo PipelineInfo{};
	PipelineInfo.vertex_shader = pShader->m_aStage[int(FGpuShaderStage::VERTEX)];
	PipelineInfo.fragment_shader = pShader->m_aStage[int(FGpuShaderStage::FRAGMENT)];
	PipelineInfo.vertex_input_state = VertexInputState;
	PipelineInfo.primitive_type = FGpuTranslation_SDL::ToPrimitive(pGeometry->GetPrimitive());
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
	for (auto It = m_Pipelines.GetIterator(); It.IsValid(); ++It)
	{
		if (*It)
			SDL_ReleaseGPUComputePipeline(m_pSDLDevice, *It);
	}

	m_Pipelines.Clear();
	m_pSDLDevice = nullptr;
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

	SDL_GPUComputePipelineCreateInfo CreateInfo{};
	CreateInfo.code_size = pData->m_ByteCode.GetNum();
	CreateInfo.code = pData->m_ByteCode.GetPtr();
	CreateInfo.entrypoint = "main";
	CreateInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
	CreateInfo.num_samplers = pData->m_Reflection.m_nSamplers;
	CreateInfo.num_readonly_storage_textures = 0;
	CreateInfo.num_readonly_storage_buffers = 0;
	CreateInfo.num_readwrite_storage_textures = pData->m_Reflection.m_nStorageTextures;
	CreateInfo.num_readwrite_storage_buffers = pData->m_Reflection.m_nStorageBuffers;
	CreateInfo.num_uniform_buffers = pData->m_Reflection.m_nUniformBuffers;
	CreateInfo.threadcount_x = pData->m_Reflection.m_LocalSizeX;
	CreateInfo.threadcount_y = pData->m_Reflection.m_LocalSizeY;
	CreateInfo.threadcount_z = pData->m_Reflection.m_LocalSizeZ;

	SDL_GPUComputePipeline* pPipeline = nullptr;
#ifdef F_WITH_SDL_SHADERCROSS
	if (SDL_strcmp(SDL_GetGPUDeviceDriver(m_pSDLDevice), "vulkan") != 0)
	{
		SDL_ShaderCross_SPIRV_Info SpirvInfo{};
		SpirvInfo.bytecode = pData->m_ByteCode.GetPtr();
		SpirvInfo.bytecode_size = pData->m_ByteCode.GetNum();
		SpirvInfo.entrypoint = "main";
		SpirvInfo.shader_stage = SDL_SHADERCROSS_SHADERSTAGE_COMPUTE;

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
		pPipeline = SDL_CreateGPUComputePipeline(m_pSDLDevice, &CreateInfo);
	}

	if (pPipeline == nullptr)
	{
		FLog::Error("[SDLGpuDrv] SDL_CreateGPUComputePipeline failed: %s", SDL_GetError());
		return nullptr;
	}

	m_Pipelines[Key] = pPipeline;
	return pPipeline;
}
