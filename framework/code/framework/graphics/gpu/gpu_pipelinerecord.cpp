// ----------------------------------------------------------------
// File: gpu_pipelinerecord.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/container/serialize.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/io/serialize.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "gpu_pipelinerecord.h"

static constexpr uint32 F_GPU_PIPELINE_RECORD_SIGNATURE = F_FOURCC('F', 'P', 'R', '1');

// ----------------------------------------------------------------
// Function:	FGpuPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineRecord::FGpuPipelineRecord(const FGpuContext* pGpuContext) : m_ContextName(pGpuContext->GetInfo().m_ShortName)
{
}

// ----------------------------------------------------------------
// Function:	FGpuPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineRecord::FGpuPipelineRecord(const FGpuContext* pGpuContext, FArray<FGpuPipelineDesc>&& Descs)
	: m_ContextName(pGpuContext->GetInfo().m_ShortName)
	, m_Descs(FMove(Descs))
{
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuPipelineRecord::Read(FReader& rReader)
{
	uint32 Signature = 0;
	FString ContextName;
	rReader >> Signature;
	rReader >> ContextName;

	if (!rReader.IsReady() || Signature != F_GPU_PIPELINE_RECORD_SIGNATURE || ContextName != m_ContextName)
		return false;

	rReader >> m_Descs;

	return rReader.IsReady();
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuPipelineRecord::Write(FWriter& rWriter) const
{
	rWriter << F_GPU_PIPELINE_RECORD_SIGNATURE;
	rWriter << m_ContextName;
	rWriter << m_Descs;

	return rWriter.IsReady();
}

// ----------------------------------------------------------------
// Function:	GetHash
// Description:	Hash the serialized form, the struct itself carries a debug string in some configurations
// ----------------------------------------------------------------
uint64 FGpuPipelineRecord::GetHash() const
{
	FMemoryWriter Writer;
	for (const FGpuPipelineDesc& Desc : m_Descs)
		Writer << Desc;

	return FHash64(Writer.GetPtr(), size_t(Writer.GetSize()));
}
