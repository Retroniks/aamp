// ----------------------------------------------------------------
// File: decoder.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <functional>
#include <sdk/miniaudio/miniaudio_decoding.h>
#include <framework/base/io/stream.h>
#include "decoder.h"

FThreadPool AudioThreadPool("AudioDecoder", 1);

int FAudioDecodeBuffer::ms_DecodeBufferSizeMS = 2000;

// Number of seek points to generate when opening a file. Only used by the mp3 backend which otherwise seeks by decoding from the start
inline constexpr ma_uint32 F_DECODER_SEEK_POINT_COUNT = 512;

// ----------------------------------------------------------------
// Function:	ma_decoder_read
// Description:	N/A
// ----------------------------------------------------------------
static ma_result ma_decoder_read(ma_decoder* pDecoder, void* pBufferOut, size_t bytesToRead, size_t* pBytesRead)
{
	FReader* pReader = (FReader*)pDecoder->pUserData;
	*pBytesRead = (size_t)pReader->Read(pBufferOut, bytesToRead);
	return MA_SUCCESS;
}

// ----------------------------------------------------------------
// Function:	ma_decoder_seek
// Description:	N/A
// ----------------------------------------------------------------
static ma_result ma_decoder_seek(ma_decoder* pDecoder, ma_int64 byteOffset, ma_seek_origin origin)
{
	FSeekOrigin SeekOrigin;
	switch (origin)
	{
	case ma_seek_origin_start:
		SeekOrigin = FSeekOrigin::BEGIN;
		break;
	case ma_seek_origin_end:
		SeekOrigin = FSeekOrigin::END;
		break;
	default: // ma_seek_origin_current
		SeekOrigin = FSeekOrigin::CURRENT;
		break;
	}

	FReader* pReader = (FReader*)pDecoder->pUserData;
	if (pReader->Seek(SeekOrigin, byteOffset))
		return MA_SUCCESS;
	else
		return MA_ERROR;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::Alloc(int SampleRate, int nChannels)
{
	F_ASSERT(m_pBuffer == nullptr);

	m_nMaxFrames = ms_DecodeBufferSizeMS * SampleRate / 1000;
	m_nFramesLeft = 0;
	m_nFramesRead = 0;
	m_nChannels = nChannels;
	m_bReady.store(false, std::memory_order_relaxed);
	m_bEOF = false;

	m_pBuffer = (float32*)FMemory::AllocAligned(m_nMaxFrames * nChannels * sizeof(*m_pBuffer), 16);
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::Free()
{
	AudioThreadPool.WaitJob(m_hProduceJob);
	m_hProduceJob.Invalidate();

	if (m_pBuffer)
	{
		FMemory::FreeAligned(m_pBuffer);
		m_pBuffer = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::Reset()
{
	AudioThreadPool.WaitJob(m_hProduceJob);
	m_hProduceJob.Invalidate();

	m_nFramesLeft = 0;
	m_nFramesRead = 0;
	m_bEOF = false;
	m_bReady.store(false, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	Produce
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::Produce(ma_decoder* pDecoder)
{
	F_ASSERT(m_nFramesLeft == 0 && m_nChannels == pDecoder->outputChannels);

	ma_uint64 nDecodedFrames;
	ma_decoder_read_pcm_frames(pDecoder, m_pBuffer, m_nMaxFrames, &nDecodedFrames);

	m_nFramesLeft = (uint32)nDecodedFrames;
	m_nFramesRead = 0;
	m_bEOF = nDecodedFrames < m_nMaxFrames;
	m_bReady.store(true, std::memory_order_release);
}

// ----------------------------------------------------------------
// Function:	ProduceAsync
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::ProduceAsync(ma_decoder* pDecoder)
{
	m_bReady.store(false, std::memory_order_relaxed);
	m_hProduceJob = AudioThreadPool.Schedule(
		[this, pDecoder]()
		{
			Produce(pDecoder);
		}
	);
}

// ----------------------------------------------------------------
// Function:	Consume
// Description:	N/A
// ----------------------------------------------------------------
int FAudioDecodeBuffer::Consume(FArray<float32, 16>& rOutData, uint nFrames)
{
	if (!IsReady())
	{
		FLog::Error("[FAudioDecoder] Starvation");
		return 0;
	}

	F_ASSERT(m_nFramesLeft > 0);

	const uint nFramesConsumed = FMin(nFrames, m_nFramesLeft);
	const uint nSamplesConsumed = nFramesConsumed * m_nChannels;
	const uint iReadPointer = m_nFramesRead * m_nChannels;

	rOutData.Append(m_pBuffer + iReadPointer, nSamplesConsumed);

	m_nFramesLeft -= nFramesConsumed;
	m_nFramesRead += nFramesConsumed;

	return nFramesConsumed;
}

// ----------------------------------------------------------------
// Function:	SetGlobalDecodeBufferSize
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecodeBuffer::SetGlobalDecodeBufferSize(int BufferSizeMS)
{
	F_ASSERT(BufferSizeMS > 0);
	ms_DecodeBufferSizeMS = BufferSizeMS;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FAudioDecoder
// Description:	N/A
// ----------------------------------------------------------------
FAudioDecoder::FAudioDecoder()
{
}

// ----------------------------------------------------------------
// Function:	~FAudioDecoder
// Description:	N/A
// ----------------------------------------------------------------
FAudioDecoder::~FAudioDecoder()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoder::Open(FUniquePtr<FReader> Reader, int SampleRate, int nChannels)
{
	Close();

	m_Reader = Reader;
	m_iConsumeBuffer = 0;
	m_nChannels = nChannels;
	m_nPlayedFrames.store(0, std::memory_order_relaxed);
	m_nLengthFrames = 0;
	m_bWaitingOnInitialDecode = true;
	m_Decoder.Reset(new ma_decoder);

	ma_decoder_config Config = ma_decoder_config_init(ma_format_f32, nChannels, SampleRate);
	Config.seekPointCount = F_DECODER_SEEK_POINT_COUNT;
	if (ma_decoder_init(ma_decoder_read, ma_decoder_seek, m_Reader.GetPtr(), &Config, m_Decoder) != MA_SUCCESS)
	{
		m_Decoder.Reset();
		m_Reader.Reset();
		return false;
	}

	ma_uint64 nLengthFrames = 0;
	if (ma_decoder_get_length_in_pcm_frames(m_Decoder, &nLengthFrames) == MA_SUCCESS)
		m_nLengthFrames = nLengthFrames;

	// Init decode buffers
	m_aDecodeBuffers[0].Alloc(SampleRate, nChannels);
	m_aDecodeBuffers[0].ProduceAsync(m_Decoder);
	m_aDecodeBuffers[1].Alloc(SampleRate, nChannels);

	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecoder::Close()
{
	m_aDecodeBuffers[0].Free();
	m_aDecodeBuffers[1].Free();

	if (m_Decoder)
	{
		ma_decoder_uninit(m_Decoder);
		m_Decoder.Reset();
	}

	m_Reader.Reset();
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoder::Seek(uint64 Frame)
{
	if (!m_Decoder.IsValid())
		return false;

	if (m_nLengthFrames > 0)
		Frame = FMin(Frame, m_nLengthFrames);

	// Wait for pending decoding before touching the decoder
	m_aDecodeBuffers[0].Reset();
	m_aDecodeBuffers[1].Reset();

	const bool bSuccess = ma_decoder_seek_to_pcm_frame(m_Decoder, Frame) == MA_SUCCESS;
	if (!bSuccess)
		FLog::Warning("[FAudioDecoder] Failed to seek to frame %llu", (unsigned long long)Frame);

	// Restart decoding even on failure to keep playing from wherever the decoder ended up
	ma_uint64 nCursorFrames = 0;
	ma_decoder_get_cursor_in_pcm_frames(m_Decoder, &nCursorFrames);
	m_nPlayedFrames.store(nCursorFrames, std::memory_order_relaxed);
	m_iConsumeBuffer = 0;
	m_bWaitingOnInitialDecode = true;
	m_aDecodeBuffers[0].ProduceAsync(m_Decoder);

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	DecodeFrames
// Description:	N/A
// ----------------------------------------------------------------
FAudioDecoder::LDecodedAudio FAudioDecoder::DecodeFrames(int nFrames)
{
	LDecodedAudio DecodedAudio;
	FAudioDecodeBuffer& rCurrentBuffer = m_aDecodeBuffers[m_iConsumeBuffer];
	FAudioDecodeBuffer& rNextBuffer = m_aDecodeBuffers[m_iConsumeBuffer ^ 1];

	F_ASSERT(m_Decoder.IsValid() && nFrames < rCurrentBuffer.GetMaxFrames());

	if (!rCurrentBuffer.IsReady())
	{
		if (!m_bWaitingOnInitialDecode)
			FLog::Error("[FAudioDecoder] Starvation");

		return DecodedAudio;
	}

	if (rCurrentBuffer.IsEmpty())
	{
		F_ASSERT(rCurrentBuffer.IsEOF());
		DecodedAudio.m_bEOF = true;
		return DecodedAudio;
	}

	if (m_bWaitingOnInitialDecode)
	{
		// Start decoding next buffer
		rNextBuffer.ProduceAsync(m_Decoder);
		m_bWaitingOnInitialDecode = false;
	}

	m_TempBuffer.Clear();

	// Consume from current buffer
	nFrames -= rCurrentBuffer.Consume(m_TempBuffer, nFrames);
	DecodedAudio.m_bEOF = rCurrentBuffer.IsEOF();

	if (!DecodedAudio.m_bEOF)
	{
		// Swap buffers and start producing next buffer
		if (rCurrentBuffer.IsEmpty())
		{
			m_iConsumeBuffer ^= 1;
			rCurrentBuffer.ProduceAsync(m_Decoder);
		}

		// Consume remaining samples from next buffer if we drained the current buffer
		if (nFrames > 0)
		{
			nFrames -= rNextBuffer.Consume(m_TempBuffer, nFrames);
			DecodedAudio.m_bEOF = rNextBuffer.IsEOF();
		}
	}

	DecodedAudio.m_pBuffer = m_TempBuffer.GetPtr();
	DecodedAudio.m_nSamples = m_TempBuffer.GetNum();

	m_nPlayedFrames.fetch_add(DecodedAudio.m_nSamples / m_nChannels, std::memory_order_relaxed);

	return DecodedAudio;
}

