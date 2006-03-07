// ----------------------------------------------------------------
// File: sample.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SOUND_SAMPLE
#define FRAMEWORK_SOUND_SAMPLE

#include <foo/base/base.h>
#include <framework/func/staticvector.h>
#include <framework/sound/audioserver.h>

namespace NFoo
{
	class CInputStream;
}

namespace NFramework
{
	class CMixerVoice;

	//
	// Sample
	//
	class ISample
	{
	public:
		virtual ~ISample()	{ }
		virtual void			Poll() { }
	};

	//
	// Memory Sample
	//
	class CMemorySample : public ISample
	{
	public:
		CMemorySample();
		~CMemorySample();

		bool					LoadWAV(NFoo::CInputStream &);
		bool					LoadOGG(const int8 *);
		bool					LoadRAW(const int16 *, uint32);

		void					Play(CAudioServer::CVoiceLump *, int Channel = -1, uint8 Volume = 128, int8 Panning = 0);
		void					EnableLooping(int32 Start = -1, int32 End = -1);

		const int16*			GetData(int i)								const	{ return m_pData[i]; }
		uint32					GetDataLength()								const	{ return m_DataLength; }
		uint32					GetSampleRate()								const	{ return m_SampleRate; }

	private:
		void					DoPadding();

		uint32					m_SampleRate;
		uint32					m_DataLength;
		int16*					m_pData[2];

		CMixerVoice*			m_pVoice;
	};

	//
	// Stream Sample
	//
	class CStreamSample : public ISample
	{
		enum
		{
			EBufferSize = 44100 * 5
		};

	public:
		CStreamSample();
		~CStreamSample();

		bool					Load(NFoo::CInputStream &);
		void					Play(CAudioServer::CVoiceLump *, int Channel = -1, uint8 Volume = 128, int8 Panning = 0);
		void					Poll();

	private:
		void					DoPadding();
		void					FillFirstHalf();
		void					FillSecondHalf();

		uint8					m_BufferToFill;
		NFoo::CInputStream*		m_pStream;
		int16*					m_pData[2];
		uint32					m_BufferFillBytes;
		uint32					m_SampleRate;

		int16*					m_pTempBuffer;

		CMixerVoice*			m_pVoice;
	};
}

#endif
