// ----------------------------------------------------------------
// File: gpu_context.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <algorithm>
#include "gpu_attribute.h"
#include "gpu_command.h"
#include "gpu_context.h"
#include "gpu_resourcemanager.h"
#include "gpu_sampler.h"
#include "gpu_pipeline_util.h"

// Mapping from FGpuBuiltinSampler to FGpuSamplerDesc
static constexpr FGpuSamplerDesc BUILTIN_SAMPLER_DESCS[F_GPU_SAMPLER_COUNT] =
{
	{ F_GPU_TEXTURE_FILTER_NEAREST,			F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_NEAREST
	{ F_GPU_TEXTURE_FILTER_NEAREST,			F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_NEAREST_CLAMP
	{ F_GPU_TEXTURE_FILTER_NEAREST_MIPMAP,	F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_NEAREST_MIPMAP
	{ F_GPU_TEXTURE_FILTER_NEAREST_MIPMAP,	F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_NEAREST_MIPMAP_CLAMP
	{ F_GPU_TEXTURE_FILTER_BILINEAR,		F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_BILINEAR
	{ F_GPU_TEXTURE_FILTER_BILINEAR,		F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_BILINEAR_CLAMP
	{ F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP,	F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_BILINEAR_MIPMAP
	{ F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP,	F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_BILINEAR_MIPMAP_CLAMP
	{ F_GPU_TEXTURE_FILTER_SHADOW,			F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_SHADOW
};

// ----------------------------------------------------------------
// Function:	EndDispatch
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContextStats::EndDispatch(size_t nConstantBytes, size_t nConstantCapacity)
{
	m_nGeometryCommands = m_nDispatchGeometryCommands;
	m_nComputeDispatches = m_nDispatchComputeDispatches;
	m_nPeakDrawsPerFrame = FMax(m_nPeakDrawsPerFrame, m_nGeometryCommands + m_nComputeDispatches);
	m_nDispatchGeometryCommands = 0;
	m_nDispatchComputeDispatches = 0;
	m_nPeakConstantBytes = FMax(m_nPeakConstantBytes, nConstantBytes);
	m_nConstantCapacity = nConstantCapacity;
}

// ----------------------------------------------------------------
// Function:	~FGpuContext
// Description:	N/A
// ----------------------------------------------------------------
FGpuContext::~FGpuContext() = default;

// ----------------------------------------------------------------
// Function:	DestroyBuiltinSamplers
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext::DestroyBuiltinSamplers()
{
	for (FUniquePtr<FGpuSampler>& rSampler : m_aBuiltinSamplers)
		rSampler.Reset();
}

// ----------------------------------------------------------------
// Function:	GetBuiltinSampler
// Description:	Returns a builtin sampler, creating it on first use
// ----------------------------------------------------------------
FGpuSampler* FGpuContext::GetBuiltinSampler(FGpuBuiltinSampler Sampler)
{
	F_ASSERT(Sampler >= 0 && Sampler < F_GPU_SAMPLER_COUNT);

	if (!m_aBuiltinSamplers[Sampler])
		m_aBuiltinSamplers[Sampler].Reset(CreateSampler(BUILTIN_SAMPLER_DESCS[Sampler]));

	return m_aBuiltinSamplers[Sampler].GetPtr();
}


// ----------------------------------------------------------------
// Function:	SortCommandBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext::SortCommandBuffer(FGpuCommandBufferDesc& rCommandBuffer)
{
	// Check if the command type is a barrier that should prevent sorting across it
	const auto IsSortBarrier = [](const FGpuCommand* pCommand) -> bool
	{
		if (pCommand->m_Type == F_GPU_COMMAND_BEGIN_RENDER || pCommand->m_Type == F_GPU_COMMAND_END_RENDER || pCommand->m_Type == F_GPU_COMMAND_CHAIN || pCommand->m_Type == F_GPU_COMMAND_DISPATCH_COMPUTE)
			return true;
		if (pCommand->m_Type == F_GPU_COMMAND_RENDER_GEOMETRY)
			return static_cast<const FGpuCommand_Geometry*>(pCommand)->m_BarrierFlags != F_GPU_BARRIER_NONE;

		return false;
	};

	// Sorts a range of commands using std::sort
	const auto SortCommandRange = [](FGpuCommand const** ppCommands, int iFirst, int iLast)
	{
		// Command compare function
		const auto CompareCommands = [](const FGpuCommand* pA, const FGpuCommand* pB) -> bool
		{
			// Sort on priority
			if (pA->m_Priority != pB->m_Priority)
				return pA->m_Priority < pB->m_Priority;

			if (pA->m_pGraphicsAttrib != nullptr && pB->m_pGraphicsAttrib != nullptr)
			{
				// Sort on shader
				if (pA->m_pGraphicsAttrib->m_Shader != pB->m_pGraphicsAttrib->m_Shader)
					return pA->m_pGraphicsAttrib->m_Shader < pB->m_pGraphicsAttrib->m_Shader;

				// Sort on shader combination
				if (pA->m_pGraphicsAttrib->m_ShaderCombination != pB->m_pGraphicsAttrib->m_ShaderCombination)
					return pA->m_pGraphicsAttrib->m_ShaderCombination < pB->m_pGraphicsAttrib->m_ShaderCombination;

				// Sort on render state (blend, ZTest, cull, raster mode, etc.)
				const auto StateKeyA = FGpuPipelineUtil::GetStateKey(*pA->m_pGraphicsAttrib);
				const auto StateKeyB = FGpuPipelineUtil::GetStateKey(*pB->m_pGraphicsAttrib);
				if (StateKeyA != StateKeyB)
					return StateKeyA < StateKeyB;

				// Sort on stencil state
				const auto StencilKeyA = FGpuPipelineUtil::GetStencilKey(*pA->m_pGraphicsAttrib);
				const auto StencilKeyB = FGpuPipelineUtil::GetStencilKey(*pB->m_pGraphicsAttrib);
				if (StencilKeyA != StencilKeyB)
					return StencilKeyA < StencilKeyB;

				// Sort on depth offset
				if (pA->m_pGraphicsAttrib->m_DepthOffset != pB->m_pGraphicsAttrib->m_DepthOffset)
					return pA->m_pGraphicsAttrib->m_DepthOffset < pB->m_pGraphicsAttrib->m_DepthOffset;

				// Sort on vertex layout and primitive topology
				if (pA->m_Type == F_GPU_COMMAND_RENDER_GEOMETRY && pB->m_Type == F_GPU_COMMAND_RENDER_GEOMETRY)
				{
					const auto* pGeomA = static_cast<const FGpuCommand_Geometry*>(pA);
					const auto* pGeomB = static_cast<const FGpuCommand_Geometry*>(pB);
					if (pGeomA->m_pGeometry != nullptr && pGeomB->m_pGeometry != nullptr)
						return FGpuPipelineUtil::GetGeometryHash(*pGeomA->m_pGeometry) < FGpuPipelineUtil::GetGeometryHash(*pGeomB->m_pGeometry);
				}
			}

			return false;
		};

		if (iLast - iFirst > 1)
			std::sort(ppCommands + iFirst, ppCommands + iLast, CompareCommands);
	};

	// Sort if requested
	if (rCommandBuffer.m_Flags & F_GPU_CMDBUFFERFLAG_SORT)
	{
		int iSegmentStart = 0;

		for (int iCommand = 0; iCommand < rCommandBuffer.m_nCommands; iCommand++)
		{
			if (IsSortBarrier(rCommandBuffer.m_ppCommands[iCommand]))
			{
				SortCommandRange(rCommandBuffer.m_ppCommands, iSegmentStart, iCommand);
				iSegmentStart = iCommand + 1;
			}
		}

		SortCommandRange(rCommandBuffer.m_ppCommands, iSegmentStart, rCommandBuffer.m_nCommands);
	}
}

// ----------------------------------------------------------------
// Function:	LogBeginEndRenderMismatch
// Description:	Log a command buffer dump and break when a command is encountered without a matching begin-render
// ----------------------------------------------------------------
void FGpuContext::LogBeginEndRenderMismatch(const FGpuCommand* const* ppCommands, int nCommands, int iCommand)
{
	// Translate command type to a readable name
	const auto GetCommandTypeName = [](FGpuCommandType Type) -> const char*
	{
		switch (Type)
		{
			case F_GPU_COMMAND_CHAIN:
				return "CHAIN";
			case F_GPU_COMMAND_BEGIN_RENDER:
				return "BEGIN_RENDER";
			case F_GPU_COMMAND_RENDER_GEOMETRY:
				return "RENDER_GEOMETRY";
			case F_GPU_COMMAND_END_RENDER:
				return "END_RENDER";
			case F_GPU_COMMAND_COPY_BUFFER:
				return "COPY_BUFFER";
			case F_GPU_COMMAND_DISPATCH_COMPUTE:
				return "DISPATCH_COMPUTE";
			case F_GPU_COMMAND_END_FRAME:
				return "END_FRAME";
			default:
				return "UNKNOWN";
		}
	};

	// Compute width needed to align all indices
	int IndexWidth = 1;
	for (int n = nCommands - 1; n >= 10; n /= 10)
		IndexWidth++;

	// Dump every command in the buffer
	FLog::Print("Command buffer dump (%d commands):\n", nCommands);

	for (int i = 0; i < nCommands; i++)
	{
		const FGpuCommand* pCmd = ppCommands[i];
		const bool bError = i == iCommand;

		switch (pCmd->m_Type)
		{
			case F_GPU_COMMAND_CHAIN:
			{
				const FGpuCommand_Chain* p = static_cast<const FGpuCommand_Chain*>(pCmd);
				FLog::Print(" [%*d] CHAIN  nCommands=%d%s\n", IndexWidth, i, int(p->m_nCommands), bError ? "  <-- ERROR" : "");
				break;
			}
			case F_GPU_COMMAND_BEGIN_RENDER:
			{
				const FGpuCommand_BeginRender* p = static_cast<const FGpuCommand_BeginRender*>(pCmd);
				const uint8 Flags = p->m_ClearFlags;
				FLog::Print(" [%*d] BEGIN_RENDER  fb=%p  clear=%s%s%s%s\n",
					IndexWidth,
					i,
					static_cast<const void*>(p->m_pFramebuffer),
					Flags & F_GPU_CLEAR_COLOR   ? "color "   : "",
					Flags & F_GPU_CLEAR_DEPTH   ? "depth "   : "",
					Flags & F_GPU_CLEAR_STENCIL ? "stencil " : "",
					bError ? " <-- ERROR" : "");
				break;
			}
			case F_GPU_COMMAND_RENDER_GEOMETRY:
			{
				const FGpuCommand_Geometry* p = static_cast<const FGpuCommand_Geometry*>(pCmd);
				FLog::Print(" [%*d] RENDER_GEOMETRY  geo=%p%s\n", IndexWidth, i, static_cast<const void*>(p->m_pGeometry), bError ? "  <-- ERROR" : "");
				break;
			}
			default:
			{
				FLog::Print(" [%*d] %s%s\n", IndexWidth, i, GetCommandTypeName(pCmd->m_Type), bError ? "  <-- ERROR" : "");
				break;
			}
		}
	}

	FLog::FatalError("[GpuDrv] Mismatching begin/end render commands: %s at index %d has no preceding BEGIN_RENDER", GetCommandTypeName(ppCommands[iCommand]->m_Type), iCommand);
}
