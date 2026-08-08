// ----------------------------------------------------------------
// File: gpu_pipelinecache.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>

class FReader;
class FWriter;
class FGpuContext;
class FGpuPipelineRecord;

// ----------------------------------------------------------------
// Class:		FGpuPipelineCacheFile
// Description:	API level pipeline cache stored on disk
// ----------------------------------------------------------------
class FGpuPipelineCacheFile
{
public:
	explicit FGpuPipelineCacheFile(const FGpuContext* pGpuContext);
	FGpuPipelineCacheFile(const FGpuContext* pGpuContext, const FGpuPipelineRecord& Record, FArray<uint8>&& PipelineData);
	~FGpuPipelineCacheFile() = default;

	// Read a cache, returns false when it is unusable by this build and should be discarded
	bool Read(FReader& rReader);
	// Write the cache, returns false when the stream would not take it
	bool Write(FWriter& rWriter) const;
	// Returns true when the record this cache was built from has changed since
	bool IsStale(const FGpuPipelineRecord& Record) const;

	// Returns the opaque API pipeline cache payload
	const FArray<uint8>& GetPipelineData() const { return m_PipelineData; }

private:
	FString m_ContextName;
	FArray<uint8> m_PipelineData;
	uint64 m_RecordHash = 0;
};
