// ----------------------------------------------------------------
// File: decoder.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/atomic.h>
#include <framework/base/concurrency/threadpool.h>

class FReader;
struct ma_decoder;

// ----------------------------------------------------------------
// Class:		FAudioDecodeBuffer
// Description: N/A
// ----------------------------------------------------------------
class FAudioDecodeBuffer
{
public:
	FAudioDecodeBuffer() { }
	~FAudioDecodeBuffer() { Free(); }

	void Alloc(int SampleRate, int nChannels);
	void Free();

	void Produce(ma_decoder* pDecoder);
	void ProduceAsync(ma_decoder* pDecoder);

	int Consume(FArrayPOD<fp32, 16>& rOutData, int nFrames);

	int GetMaxFrames() const { return m_nMaxFrames; }
	bool IsReady() const { return m_bReady; }
	bool IsEmpty() const { return m_nFramesLeft == 0; }
	bool IsEOF() const { return m_bEOF; }

	static void SetGlobalDecodeBufferSize(int BufferSizeMS);
	static int GetGlobalDecodeBufferSize() { return ms_DecodeBufferSizeMS; }

private:
	atomic<bool> m_bReady = false;
	FJobHandle m_hProduceJob;
	fp32* m_pBuffer = nullptr;
	uint m_nMaxFrames = 0;
	uint m_nFramesLeft = 0;
	uint m_nFramesRead = 0;
	uint m_nChannels = 0;
	bool m_bEOF = false;

	static int ms_DecodeBufferSizeMS;
};

// ----------------------------------------------------------------
// Class:		FAudioDecoder
// Description: Decoder for various audio file formats
// ----------------------------------------------------------------
class FAudioDecoder
{						
public:
	struct LDecodedAudio
	{
		fp32* m_pBuffer = nullptr;
		uint m_nSamples = 0;
		bool m_bEOF = false;
	};

	FAudioDecoder();
	~FAudioDecoder();

	bool Open(FUniquePtr<FReader> Reader, int SampleRate, int nChannels);
	void Close();

	LDecodedAudio DecodeFrames(int nFrames);

private:
	FUniquePtr<ma_decoder> m_Decoder;
	FUniquePtr<FReader> m_Reader;
	FArrayPOD<fp32, 16> m_TempBuffer;

	FAudioDecodeBuffer m_aDecodeBuffers[2];
	uint32 m_iConsumeBuffer = 0;
	bool m_bWaitingOnInitialDecode = false;
};
