// ----------------------------------------------------------------
// File: wavwriter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/random/random.h>

class FWriter;

// ----------------------------------------------------------------
// Class:		FWavWriter
// Description:	Writes 16-bit PCM WAV files with TPDF dither from a fixed seed
// ----------------------------------------------------------------
class FWavWriter
{
	F_DELETE_COPY_MOVE_ASSIGN(FWavWriter);

public:
	FWavWriter() = default;
	~FWavWriter();

	// Write the header with zero sizes at the current position of the writer
	bool Open(FWriter& rWriter, uint nChannels, uint SampleRate);
	// Write interleaved frames in [-1, 1], fails on a short write or at the 4 GB size limit
	bool Write(const float32* pFrames, uint nFrames);
	// Patch the RIFF and data sizes, fails if any write failed
	bool Close();

	// Returns true if open
	bool IsOpen() const { return m_pWriter != nullptr; }

private:
	FArray<int16> m_Samples;
	FRandom m_Random;
	FWriter* m_pWriter = nullptr;
	fint m_HeaderPosition = 0;
	uint64 m_nDataBytes = 0;
	uint m_nChannels = 0;
	bool m_bFailed = false;
};
