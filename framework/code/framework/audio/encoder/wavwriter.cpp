// ----------------------------------------------------------------
// File: wavwriter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/io/memorystream.h>
#include "wavwriter.h"

// Constants
constexpr fint F_WAV_PCM_HEADER_SIZE = 44;
constexpr fint F_WAV_FLOAT_HEADER_SIZE = 58;
constexpr fint F_WAV_RIFF_SIZE_OFFSET = 4;
constexpr fint F_WAV_FLOAT_FACT_LENGTH_OFFSET = 46;
constexpr fint F_WAV_MAX_RIFF_SIZE = FNumericLimits<uint32>::GetMax();
constexpr uint16 F_WAV_FORMAT_PCM = 1;
constexpr uint16 F_WAV_FORMAT_IEEE_FLOAT = 3;

// ----------------------------------------------------------------
// Function:	GetHeaderSize
// Description:	Size of the header written for the format, the data follows it
// ----------------------------------------------------------------
static fint GetHeaderSize(const FWavSampleFormat SampleFormat)
{
	return SampleFormat == FWavSampleFormat::FLOAT_32 ? F_WAV_FLOAT_HEADER_SIZE : F_WAV_PCM_HEADER_SIZE;
}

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
bool FWavWriter::Open(FWriter& rWriter, uint nChannels, uint SampleRate, const FWavSampleFormat SampleFormat)
{
	F_ASSERT(!IsOpen());

	if (nChannels == 0 || nChannels > 0xFFFF || SampleRate == 0)
		return false;

	const bool bFloat = SampleFormat == FWavSampleFormat::FLOAT_32;
	const uint BytesPerSample = GetBytesPerSample(SampleFormat);
	const uint BlockAlign = nChannels * BytesPerSample;

	// Built in memory since WriteLE does not report failure, then written to the target in one checked write
	FMemoryWriter Header;
	Header.Write("RIFF", 4);
	Header.WriteLE(uint32(0));
	Header.Write("WAVE", 4);
	Header.Write("fmt ", 4);
	Header.WriteLE(uint32(bFloat ? 18 : 16));
	Header.WriteLE(bFloat ? F_WAV_FORMAT_IEEE_FLOAT : F_WAV_FORMAT_PCM);
	Header.WriteLE(uint16(nChannels));
	Header.WriteLE(uint32(SampleRate));
	Header.WriteLE(uint32(SampleRate * BlockAlign));
	Header.WriteLE(uint16(BlockAlign));
	Header.WriteLE(uint16(BytesPerSample * 8));

	// Formats other than PCM have an extension size and a fact chunk with the number of frames
	if (bFloat)
	{
		Header.WriteLE(uint16(0));
		Header.Write("fact", 4);
		Header.WriteLE(uint32(4));
		F_ASSERT(Header.GetSize() == F_WAV_FLOAT_FACT_LENGTH_OFFSET);
		Header.WriteLE(uint32(0));
	}

	Header.Write("data", 4);
	Header.WriteLE(uint32(0));
	F_ASSERT(Header.GetSize() == GetHeaderSize(SampleFormat));

	const fint HeaderPosition = rWriter.GetPosition();
	if (!Header.WriteTo(rWriter))
		return false;

	m_pWriter = &rWriter;
	m_HeaderPosition = HeaderPosition;
	m_nDataBytes = 0;
	m_nChannels = nChannels;
	m_SampleFormat = SampleFormat;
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
	if (nFrames == 0)
		return true;

	const fint nSamples = fint(nFrames) * m_nChannels;
	const fint nBytes = nSamples * GetBytesPerSample(m_SampleFormat);

	const fint RiffSize = GetHeaderSize(m_SampleFormat) - 8 + m_nDataBytes + nBytes;
	if (nBytes > FNumericLimits<int>::GetMax() || RiffSize > F_WAV_MAX_RIFF_SIZE)
	{
		m_bFailed = true;
		return false;
	}

	m_Samples.SetNum(int(nBytes));
	uint8* pBytes = m_Samples.GetPtr();

	switch (m_SampleFormat)
	{
		case FWavSampleFormat::INT_16:
			for (uint i = 0; i < nSamples; i++)
			{
				// TPDF dither of one LSB peak, clamped before rounding so out of range input cannot overflow
				const float32 Dither = pFrames[i] != 0.0f ? m_Random.RandomFloat32Exc() - m_Random.RandomFloat32Exc() : 0.0f;
				const int32 Sample = FMath::RoundToInt32(FClamp(pFrames[i] * 32767.0f + Dither, -32768.0f, 32767.0f));
				*pBytes++ = uint8(Sample);
				*pBytes++ = uint8(Sample >> 8);
			}
			break;

		case FWavSampleFormat::INT_24:
			for (uint i = 0; i < nSamples; i++)
			{
				// The same dither as 16-bit with the LSB of 24-bit, in float64 since float32 loses the fraction of the dither at this scale
				const float32 Dither = pFrames[i] != 0.0f ? m_Random.RandomFloat32Exc() - m_Random.RandomFloat32Exc() : 0.0f;
				const int32 Sample = FMath::RoundToInt32(FClamp(float64(pFrames[i]) * 8388607.0 + Dither, -8388608.0, 8388607.0));
				*pBytes++ = uint8(Sample);
				*pBytes++ = uint8(Sample >> 8);
				*pBytes++ = uint8(Sample >> 16);
			}
			break;

		case FWavSampleFormat::FLOAT_32:
			for (uint i = 0; i < nSamples; i++)
			{
				const uint32 Bits = std::bit_cast<uint32>(pFrames[i]);
				*pBytes++ = uint8(Bits);
				*pBytes++ = uint8(Bits >> 8);
				*pBytes++ = uint8(Bits >> 16);
				*pBytes++ = uint8(Bits >> 24);
			}
			break;
	}

	if (m_pWriter->Write(m_Samples.GetPtr(), nBytes) != nBytes)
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

	const fint HeaderSize = GetHeaderSize(m_SampleFormat);
	const fint EndPosition = rWriter.GetPosition();
	const uint32 RiffSize = uint32(HeaderSize - 8 + m_nDataBytes);
	const uint32 DataSize = uint32(m_nDataBytes);

	m_bFailed = !PatchUInt32(rWriter, m_HeaderPosition + F_WAV_RIFF_SIZE_OFFSET, RiffSize) || !PatchUInt32(rWriter, m_HeaderPosition + HeaderSize - 4, DataSize);

	if (!m_bFailed && m_SampleFormat == FWavSampleFormat::FLOAT_32)
	{
		const uint32 nFrames = uint32(m_nDataBytes / (m_nChannels * GetBytesPerSample(m_SampleFormat)));
		m_bFailed = !PatchUInt32(rWriter, m_HeaderPosition + F_WAV_FLOAT_FACT_LENGTH_OFFSET, nFrames);
	}

	rWriter.Seek(FSeekOrigin::BEGIN, EndPosition);

	return !m_bFailed;
}
