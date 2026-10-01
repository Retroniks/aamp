// ----------------------------------------------------------------
// File: wavwriter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include "wavwriter.h"

// Constants
inline constexpr uint F_WAV_HEADER_SIZE = 44;
inline constexpr uint F_WAV_RIFF_SIZE_OFFSET = 4;
inline constexpr uint F_WAV_DATA_SIZE_OFFSET = 40;
inline constexpr uint64 F_WAV_MAX_RIFF_SIZE = 0xFFFFFFFF;

// ----------------------------------------------------------------
// Function:	PatchUInt32
// Description:	Overwrite a little endian 32-bit value at the position
// ----------------------------------------------------------------
static bool PatchUInt32(FWriter& rWriter, fint Position, uint32 Value)
{
	rWriter.Seek(FSeekOrigin::BEGIN, Position);
	if (rWriter.GetPosition() != Position)
		return false;

	FMemoryWriter Buffer;
	Buffer.WriteLE(Value);

	return Buffer.WriteTo(rWriter);
}

// ----------------------------------------------------------------
// Function:	~FWavWriter
// Description:	N/A
// ----------------------------------------------------------------
FWavWriter::~FWavWriter()
{
	if (IsOpen())
		Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FWavWriter::Open(FWriter& rWriter, uint nChannels, uint SampleRate)
{
	F_ASSERT(!IsOpen());

	if (nChannels == 0 || nChannels > 0xFFFF || SampleRate == 0)
		return false;

	const uint BlockAlign = nChannels * sizeof(int16);

	// Built in memory since WriteLE does not report failure, then written to the target in one checked write
	FMemoryWriter Header;
	Header.Write("RIFF", 4);
	Header.WriteLE(uint32(0));
	Header.Write("WAVE", 4);
	Header.Write("fmt ", 4);
	Header.WriteLE(uint32(16));
	Header.WriteLE(uint16(1));
	Header.WriteLE(uint16(nChannels));
	Header.WriteLE(uint32(SampleRate));
	Header.WriteLE(uint32(SampleRate * BlockAlign));
	Header.WriteLE(uint16(BlockAlign));
	Header.WriteLE(uint16(16));
	Header.Write("data", 4);
	Header.WriteLE(uint32(0));
	F_ASSERT(Header.GetSize() == F_WAV_HEADER_SIZE);

	const fint HeaderPosition = rWriter.GetPosition();
	if (!Header.WriteTo(rWriter))
		return false;

	m_pWriter = &rWriter;
	m_HeaderPosition = HeaderPosition;
	m_nDataBytes = 0;
	m_nChannels = nChannels;
	m_bFailed = false;
	m_Random = FRandom();

	return true;
}

// ----------------------------------------------------------------
// Function:	Write
// Description:	N/A
// ----------------------------------------------------------------
bool FWavWriter::Write(const float32* pFrames, uint nFrames)
{
	F_ASSERT(IsOpen());

	if (m_bFailed)
		return false;

	const uint nSamples = nFrames * m_nChannels;
	const uint64 nBytes = uint64(nSamples) * sizeof(int16);

	if (F_WAV_HEADER_SIZE - 8 + m_nDataBytes + nBytes > F_WAV_MAX_RIFF_SIZE)
	{
		m_bFailed = true;
		return false;
	}

	m_Samples.SetNum(int(nSamples));
	int16* pSamples = m_Samples.GetPtr();

	for (uint i = 0; i < nSamples; i++)
	{
		// TPDF dither of one LSB peak, clamped before rounding so out of range input cannot overflow
		const float32 Dither = pFrames[i] != 0.0f ? m_Random.RandomFloat32Exc() - m_Random.RandomFloat32Exc() : 0.0f;
		int16 Sample = int16(FMath::RoundToInt32(FClamp(pFrames[i] * 32767.0f + Dither, -32768.0f, 32767.0f)));
		FCpu::ByteSwapCPUtoLE(Sample);
		pSamples[i] = Sample;
	}

	if (m_pWriter->Write(pSamples, fint(nBytes)) != fint(nBytes))
	{
		m_bFailed = true;
		return false;
	}

	m_nDataBytes += nBytes;

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
bool FWavWriter::Close()
{
	if (!IsOpen())
		return false;

	FWriter& rWriter = *m_pWriter;
	m_pWriter = nullptr;

	if (m_bFailed)
		return false;

	const fint EndPosition = rWriter.GetPosition();
	const uint32 RiffSize = uint32(F_WAV_HEADER_SIZE - 8 + m_nDataBytes);
	const uint32 DataSize = uint32(m_nDataBytes);

	m_bFailed = !PatchUInt32(rWriter, m_HeaderPosition + F_WAV_RIFF_SIZE_OFFSET, RiffSize) || !PatchUInt32(rWriter, m_HeaderPosition + F_WAV_DATA_SIZE_OFFSET, DataSize);
	rWriter.Seek(FSeekOrigin::BEGIN, EndPosition);

	return !m_bFailed;
}
