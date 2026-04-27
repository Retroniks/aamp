// ----------------------------------------------------------------
// File: gpu_context.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <algorithm>
#include "gpu_attribute.h"
#include "gpu_command.h"
#include "gpu_context.h"
#include "gpu_sampler.h"
#include "gpu_pipeline_util.h"

// Mapping from FGpuBuiltinSampler to FGpuSamplerDesc
static const FGpuSamplerDesc g_aBuiltinSamplerDescs[F_GPU_SAMPLER_COUNT] =
{
	{ F_GPU_TEXTURE_FILTER_NEAREST,			F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_NEAREST
	{ F_GPU_TEXTURE_FILTER_NEAREST,			F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_NEAREST_CLAMP
	{ F_GPU_TEXTURE_FILTER_BILINEAR,		F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_BILINEAR
	{ F_GPU_TEXTURE_FILTER_BILINEAR,		F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_BILINEAR_CLAMP
	{ F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP,	F_GPU_TEXTURE_WRAP_REPEAT },	// F_GPU_SAMPLER_BILINEAR_MIPMAP
	{ F_GPU_TEXTURE_FILTER_SHADOW,			F_GPU_TEXTURE_WRAP_CLAMP  },	// F_GPU_SAMPLER_SHADOW
};

// ----------------------------------------------------------------
// Function:	~FGpuContext
// Description:	N/A
// ----------------------------------------------------------------
FGpuContext::~FGpuContext()
{
}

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
		m_aBuiltinSamplers[Sampler].Reset(CreateSampler(g_aBuiltinSamplerDescs[Sampler]));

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
		return pCommand->m_Type == F_GPU_COMMAND_BEGIN_RENDER || pCommand->m_Type == F_GPU_COMMAND_END_RENDER || pCommand->m_Type == F_GPU_COMMAND_CHAIN;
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

			if (pA->m_pAttrib != nullptr && pB->m_pAttrib != nullptr)
			{
				// Sort on shader
				if (pA->m_pAttrib->m_Shader != pB->m_pAttrib->m_Shader)
					return pA->m_pAttrib->m_Shader < pB->m_pAttrib->m_Shader;

				// Sort on shader combination
				if (pA->m_pAttrib->m_ShaderCombination != pB->m_pAttrib->m_ShaderCombination)
					return pA->m_pAttrib->m_ShaderCombination < pB->m_pAttrib->m_ShaderCombination;

				// Sort on render state (blend, ZTest, cull, raster mode, etc.)
				const auto StateKeyA = FGpuPipelineUtil::GetStateKey(*pA->m_pAttrib);
				const auto StateKeyB = FGpuPipelineUtil::GetStateKey(*pB->m_pAttrib);
				if (StateKeyA != StateKeyB)
					return StateKeyA < StateKeyB;

				// Sort on stencil state
				const auto StencilKeyA = FGpuPipelineUtil::GetStencilKey(*pA->m_pAttrib);
				const auto StencilKeyB = FGpuPipelineUtil::GetStencilKey(*pB->m_pAttrib);
				if (StencilKeyA != StencilKeyB)
					return StencilKeyA < StencilKeyB;

				// Sort on depth offset
				if (pA->m_pAttrib->m_DepthOffset != pB->m_pAttrib->m_DepthOffset)
					return pA->m_pAttrib->m_DepthOffset < pB->m_pAttrib->m_DepthOffset;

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
