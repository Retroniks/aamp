// ----------------------------------------------------------------
// File: unittest_audiodecoder.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/platform/platform.h>
#include <framework/audio/decoder/decoder.h>
#include "unittest.h"

inline constexpr int F_DECODER_TEST_SAMPLE_RATE = 44100;
inline constexpr int F_DECODER_TEST_FRAMES = 44100;

// ----------------------------------------------------------------
// Function:	AppendU16
// Description:	N/A
// ----------------------------------------------------------------
static void AppendU16(FArray<uint8>& rBytes, uint32 Value)
{
	rBytes.PushBack(uint8(Value));
	rBytes.PushBack(uint8(Value >> 8));
}

// ----------------------------------------------------------------
// Function:	AppendU32
// Description:	N/A
// ----------------------------------------------------------------
static void AppendU32(FArray<uint8>& rBytes, uint32 Value)
{
	AppendU16(rBytes, Value);
	AppendU16(rBytes, Value >> 16);
}

// ----------------------------------------------------------------
// Function:	AppendTag
// Description:	N/A
// ----------------------------------------------------------------
static void AppendTag(FArray<uint8>& rBytes, const char* pTag)
{
	for (int i = 0; i < 4; i++)
		rBytes.PushBack(uint8(pTag[i]));
}

// ----------------------------------------------------------------
// Function:	GetRampSample
// Description:	Sample value of the test wav at the given frame as decoded to float32
// ----------------------------------------------------------------
static float32 GetRampSample(int iFrame)
{
	return float32(iFrame - F_DECODER_TEST_FRAMES / 2) / 32768.0f;
}

// ----------------------------------------------------------------
// Function:	CreateRampWav
// Description:	Creates a mono 16-bit PCM wav where every sample is a unique ramp value
// ----------------------------------------------------------------
static void CreateRampWav(FArray<uint8>& rBytes)
{
	const uint32 DataSize = F_DECODER_TEST_FRAMES * 2;

	AppendTag(rBytes, "RIFF");
	AppendU32(rBytes, 36 + DataSize);
	AppendTag(rBytes, "WAVE");
	AppendTag(rBytes, "fmt ");
	AppendU32(rBytes, 16);
	AppendU16(rBytes, 1);
	AppendU16(rBytes, 1);
	AppendU32(rBytes, F_DECODER_TEST_SAMPLE_RATE);
	AppendU32(rBytes, F_DECODER_TEST_SAMPLE_RATE * 2);
	AppendU16(rBytes, 2);
	AppendU16(rBytes, 16);
	AppendTag(rBytes, "data");
	AppendU32(rBytes, DataSize);

	for (int i = 0; i < F_DECODER_TEST_FRAMES; i++)
		AppendU16(rBytes, uint16(int16(i - F_DECODER_TEST_FRAMES / 2)));
}

// ----------------------------------------------------------------
// Function:	DecodeWait
// Description:	Decodes frames and waits for the asynchronous decoding. Returns false on timeout
// ----------------------------------------------------------------
static bool DecodeWait(FAudioDecoder& rDecoder, int nFrames, FAudioDecoder::LDecodedAudio& rOut)
{
	for (int i = 0; i < 5000; i++)
	{
		rOut = rDecoder.DecodeFrames(nFrames);
		if (rOut.m_nSamples > 0 || rOut.m_bEOF)
			return true;

		FPlatform::ThreadSleep(FDuration::FromMillisecondsI64(1));
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_AudioDecoderWavSeek
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_AudioDecoderWavSeek()
{
	FArray<uint8> Bytes;
	CreateRampWav(Bytes);

	FThreadPool ThreadPool("AudioDecoderTest", 1);
	FAudioDecoder Decoder;
	if (!Decoder.Open(FUniquePtr<FReader>(new FMemoryReader(Bytes.GetPtr(), Bytes.GetNum())), F_DECODER_TEST_SAMPLE_RATE, 1, &ThreadPool))
		return __LINE__;
	if (Decoder.GetLengthFrames() != F_DECODER_TEST_FRAMES)
		return __LINE__;
	if (Decoder.GetPositionFrames() != 0)
		return __LINE__;

	FAudioDecoder::LDecodedAudio Audio;

	// Decode from the start
	if (!DecodeWait(Decoder, 1000, Audio) || Audio.m_nSamples == 0)
		return __LINE__;
	if (Audio.m_pBuffer[0] != GetRampSample(0))
		return __LINE__;
	if (Decoder.GetPositionFrames() != Audio.m_nSamples)
		return __LINE__;

	// Seek forward
	const int HalfFrames = F_DECODER_TEST_FRAMES / 2;
	if (!Decoder.Seek(HalfFrames) || Decoder.GetPositionFrames() != HalfFrames)
		return __LINE__;
	if (!DecodeWait(Decoder, 1000, Audio) || Audio.m_nSamples == 0)
		return __LINE__;
	if (Audio.m_pBuffer[0] != GetRampSample(HalfFrames))
		return __LINE__;
	if (Decoder.GetPositionFrames() != HalfFrames + Audio.m_nSamples)
		return __LINE__;

	// Seek backward
	if (!Decoder.Seek(0))
		return __LINE__;
	if (!DecodeWait(Decoder, 1000, Audio) || Audio.m_nSamples == 0)
		return __LINE__;
	if (Audio.m_pBuffer[0] != GetRampSample(0))
		return __LINE__;

	// Seek past the end is clamped to the length and ends the stream
	if (!Decoder.Seek(uint64(1) << 40) || Decoder.GetPositionFrames() != F_DECODER_TEST_FRAMES)
		return __LINE__;
	do
	{
		if (!DecodeWait(Decoder, 1000, Audio))
			return __LINE__;
	}
	while (!Audio.m_bEOF);
	if (Decoder.GetPositionFrames() != F_DECODER_TEST_FRAMES)
		return __LINE__;

	// Seek back after reaching the end
	const int iFrame = 100;
	if (!Decoder.Seek(iFrame))
		return __LINE__;
	if (!DecodeWait(Decoder, 1000, Audio) || Audio.m_nSamples == 0)
		return __LINE__;
	if (Audio.m_pBuffer[0] != GetRampSample(iFrame))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("AudioDecoder", "WavSeek", FUnitTest_AudioDecoderWavSeek);
