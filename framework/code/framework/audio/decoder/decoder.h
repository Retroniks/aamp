// ----------------------------------------------------------------
// File: decoder.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/threadpool.h>

class FReader;
struct ma_decoder;

// ----------------------------------------------------------------
// Class:		FAudioDecodeBuffer
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDecodeBuffer
{
public:
	FAudioDecodeBuffer() { }
	~FAudioDecodeBuffer() { Free(); }

	// Allocate decode buffer for the given sample rate and channel count
	void Alloc(int SampleRate, int nChannels, FThreadPool* pThreadPool);
	// Free the decode buffer
	void Free();
	// Wait for a pending produce job and discard all buffered frames
	void Reset();

	// Synchronously decode audio into the buffer
	void Produce(ma_decoder* pDecoder);
	// Asynchronously decode audio into the buffer
	void ProduceAsync(ma_decoder* pDecoder);

	// Copy decoded frames into output array, returns number of frames consumed
	int Consume(FArray<float32, 16>& rOutData, uint nFrames);

	// Returns the maximum number of frames in the buffer
	int GetMaxFrames() const { return m_nMaxFrames; }
	// Returns true if the buffer is ready to consume
	bool IsReady() const { return m_bReady.load(std::memory_order_acquire); }
	// Returns true if no frames remain
	bool IsEmpty() const { return m_nFramesLeft == 0; }
	// Returns true if end of file has been reached
	bool IsEOF() const { return m_bEOF; }

	// Set the global decode buffer size in milliseconds
	static void SetGlobalDecodeBufferSize(int BufferSizeMS);
	// Returns the global decode buffer size in milliseconds
	static int GetGlobalDecodeBufferSize() { return ms_DecodeBufferSizeMS; }

private:
	std::atomic<bool> m_bReady = false;
	FJobHandle m_hProduceJob;
	FThreadPool* m_pThreadPool = nullptr;
	float32* m_pBuffer = nullptr;
	uint m_nMaxFrames = 0;
	uint m_nFramesLeft = 0;
	uint m_nFramesRead = 0;
	uint m_nChannels = 0;
	bool m_bEOF = false;

	static int ms_DecodeBufferSizeMS;
};

// ----------------------------------------------------------------
// Class:		FAudioDecoder
// Description:	Decoder for various audio file formats
// ----------------------------------------------------------------
class FAudioDecoder
{
public:
	struct LDecodedAudio
	{
		float32* m_pBuffer = nullptr;
		uint m_nSamples = 0;
		bool m_bEOF = false;
	};

	FAudioDecoder();
	~FAudioDecoder();

	// Open audio file for decoding, returns true on success
	bool Open(FUniquePtr<FReader> Reader, int SampleRate, int nChannels, FThreadPool* pThreadPool);
	// Close the decoder and release resources
	void Close();

	// Seek to the given frame and restart decoding, returns true on success. The frame is clamped to the length
	bool Seek(uint64 Frame);
	// Decode the requested number of frames, returns decoded audio info
	LDecodedAudio DecodeFrames(int nFrames);

	// Returns the length in frames or 0 if unknown
	uint64 GetLengthFrames() const { return m_nLengthFrames; }
	// Returns the number of frames handed out by DecodeFrames since the start or the last seek (thread-safe)
	uint64 GetPositionFrames() const { return m_nPlayedFrames.load(std::memory_order_relaxed); }

private:
	FUniquePtr<ma_decoder> m_Decoder;
	FUniquePtr<FReader> m_Reader;
	FArray<float32, 16> m_TempBuffer;

	FAudioDecodeBuffer m_aDecodeBuffers[2];
	std::atomic<uint64> m_nPlayedFrames = 0;
	uint64 m_nLengthFrames = 0;
	uint32 m_iConsumeBuffer = 0;
	uint32 m_nChannels = 0;
	bool m_bWaitingOnInitialDecode = false;
};
