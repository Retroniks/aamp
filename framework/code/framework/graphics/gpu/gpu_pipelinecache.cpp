// ----------------------------------------------------------------
// File: gpu_pipelinecache.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/serialize.h>
#include <framework/base/io/serialize.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_pipelinerecord.h>
#include "gpu_pipelinecache.h"

static constexpr uint32 F_GPU_PIPELINE_CACHE_SIGNATURE = F_FOURCC('F', 'P', 'C', '1');

// ----------------------------------------------------------------
// Function:	FGpuPipelineCacheFile
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineCacheFile::FGpuPipelineCacheFile(const FGpuContext* pGpuContext) : m_ContextName(pGpuContext->GetInfo().m_ShortName)
{
}

// ----------------------------------------------------------------
// Function:	FGpuPipelineCacheFile
// Description:	N/A
// ----------------------------------------------------------------
FGpuPipelineCacheFile::FGpuPipelineCacheFile(const FGpuContext* pGpuContext, const FGpuPipelineRecord& Record, FArray<uint8>&& PipelineData)
	: m_ContextName(pGpuContext->GetInfo().m_ShortName)
	, m_PipelineData(FMove(PipelineData))
	, m_RecordHash(Record.GetHash())
{
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuPipelineCacheFile::Read(FReader& rReader)
{
	uint32 Signature = 0;
	FString ContextName;
	rReader >> Signature;
	rReader >> ContextName;

	if (!rReader.IsReady() || Signature != F_GPU_PIPELINE_CACHE_SIGNATURE || ContextName != m_ContextName)
		return false;

	rReader >> m_RecordHash;
	rReader >> m_PipelineData;

	return rReader.IsReady();
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuPipelineCacheFile::Write(FWriter& rWriter) const
{
	rWriter << F_GPU_PIPELINE_CACHE_SIGNATURE;
	rWriter << m_ContextName;
	rWriter << m_RecordHash;
	rWriter << m_PipelineData;

	return rWriter.IsReady();
}

// ----------------------------------------------------------------
// Function:	IsStale
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuPipelineCacheFile::IsStale(const FGpuPipelineRecord& Record) const
{
	return m_RecordHash != Record.GetHash();
}
