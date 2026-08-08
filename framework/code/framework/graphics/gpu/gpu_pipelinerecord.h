// ----------------------------------------------------------------
// File: gpu_pipelinerecord.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include "gpu_pipeline.h"

class FReader;
class FWriter;
class FGpuContext;

// ----------------------------------------------------------------
// Class:		FGpuPipelineRecord
// Description:	Stores recorded pipeline descriptors
// ----------------------------------------------------------------
class FGpuPipelineRecord
{
public:
	FGpuPipelineRecord() = default;
	explicit FGpuPipelineRecord(const FGpuContext* pGpuContext);
	FGpuPipelineRecord(const FGpuContext* pGpuContext, FArray<FGpuPipelineDesc>&& Descs);
	~FGpuPipelineRecord() = default;

	// Read a record, returns false when it was not written by this build
	bool Read(FReader& rReader);
	// Write the record, returns false when the stream would not take it
	bool Write(FWriter& rWriter) const;

	// Returns true when nothing was recorded
	bool IsEmpty() const { return m_Descs.IsEmpty(); }
	// Returns the recorded graphics pipeline descriptors
	const FArray<FGpuPipelineDesc>& GetRecordedGraphicsDescs() const { return m_Descs; }
	// Identity of this record, computed so a hand edited record still invalidates a cache
	uint64 GetHash() const;

private:
	FString m_ContextName;
	FArray<FGpuPipelineDesc> m_Descs;
};
