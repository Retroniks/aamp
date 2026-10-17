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

// Sample format of a WAV file
enum class FWavSampleFormat : uint8
{
	INT_16,
	INT_24,
	FLOAT_32,
};

// ----------------------------------------------------------------
// Class:		FWavWriter
// Description:	Writes PCM WAV files with TPDF dither from a fixed seed
// ----------------------------------------------------------------
class FWavWriter
{
	F_DELETE_COPY_MOVE_ASSIGN(FWavWriter);

public:
	FWavWriter() = default;
	~FWavWriter();

	// Write the header with zero sizes at the current position of the writer
	bool Open(FWriter& rWriter, uint nChannels, uint SampleRate, FWavSampleFormat SampleFormat = FWavSampleFormat::INT_16);
	// Write interleaved frames in [-1, 1], integer formats clamp to that range and float keeps values outside it
	bool Write(const float32* pFrames, uint nFrames);
	// Patch the RIFF and data sizes, fails if any write failed
	bool Close();

	// Returns true if open
	bool IsOpen() const { return m_pWriter != nullptr; }

	// Returns the number of bytes of one sample in the format
	static constexpr uint GetBytesPerSample(FWavSampleFormat SampleFormat);

private:
	FArray<uint8> m_Samples;
	FRandom m_Random;
	FWriter* m_pWriter = nullptr;
	fint m_HeaderPosition = 0;
	uint64 m_nDataBytes = 0;
	uint m_nChannels = 0;
	FWavSampleFormat m_SampleFormat = FWavSampleFormat::INT_16;
	bool m_bFailed = false;
};

// ----------------------------------------------------------------
// Function:	GetBytesPerSample
// Description:	N/A
// ----------------------------------------------------------------
constexpr uint FWavWriter::GetBytesPerSample(const FWavSampleFormat SampleFormat)
{
	switch (SampleFormat)
	{
		case FWavSampleFormat::INT_16:
			return 2;
		case FWavSampleFormat::INT_24:
			return 3;
		case FWavSampleFormat::FLOAT_32:
			return 4;
	}

	return 0;
}
