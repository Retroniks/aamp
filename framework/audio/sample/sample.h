// ----------------------------------------------------------------
// File: sample.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_SAMPLE
#define FRAMEWORK_AUDIO_SAMPLE

#include <framework/base/staticvector.h>
#include <framework/audio/audiokit.h>

namespace NFramework
{
	class CInputStream;

	namespace NAudioKit
	{
		class CMixerVoice;
		class CMixerChunk;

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

			bool					LoadWAV(CInputStream &);
			bool					LoadOGG(const int8 *);
			bool					LoadRAW(const int16 *, uint32);

			void					Play(CMixerChunk *, int Channel = -1, uint8 Volume = 128, int8 Panning = 0);
			void					EnableLooping(int32 Start = -1, int32 End = -1);

			const int16*			GetData(int i)		const	{ return m_pData[i]; }
			uint32					GetDataLength()		const	{ return m_DataLength; }
			uint32					GetSampleRate()		const	{ return m_SampleRate; }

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

			bool					Load(CInputStream &);
			void					Play(CMixerChunk *, int Channel = -1, uint8 Volume = 128, int8 Panning = 0);
			void					Poll();

		private:
			void					DoPadding();
			void					FillFirstHalf();
			void					FillSecondHalf();

			uint8					m_BufferToFill;
			CInputStream*		m_pStream;
			int16*					m_pData[2];
			uint32					m_BufferFillBytes;
			uint32					m_SampleRate;

			int16*					m_pTempBuffer;

			CMixerVoice*			m_pVoice;
		};
	}
}

#endif
