// ----------------------------------------------------------------
// File: sample.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SOUND_SAMPLE
#define FRAMEWORK_SOUND_SAMPLE

#include <foo/base/base.h>
#include <framework/func/staticvector.h>
#include <framework/sound/soundserver.h>

namespace NFoo
{
	class CInputStream;
}

namespace NFramework
{
	class CMixerChannel;

	//
	// Sample
	//
	class ISample
	{
	public:
		ISample();
		virtual ~ISample() { }

		virtual void			Play(ISoundServer::CChannelGroup *, uint8 Volume = 128, int8 Panning = 0) pure;
		virtual void			Poll() { }

		void					AlterPan(int8);
		void					AlterVolume(uint8);

	protected:
		CMixerChannel*			m_pChannel;
		CSoundSource			m_SoundSource;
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

		void					Play(ISoundServer::CChannelGroup *, uint8 Volume = 128, int8 Panning = 0);
		void					EnableLooping(int32 Start = -1, int32 End = -1);

	private:
		void					DoPadding();

		uint32					m_DataLength;
		int16*					m_pData[2];
	};

	//
	// Stream Sample
	//
	class CStreamSample : public ISample
	{
		enum
		{
			EBufferSize = 0x20000
		};

	public:
		CStreamSample();
		~CStreamSample();
	
		bool					Load(NFoo::CInputStream &);
		void					Play(ISoundServer::CChannelGroup *, uint8 Volume = 128, int8 Panning = 0);
		void					Poll();

	private:
		void					DoPadding();
		void					FillFirstHalf();
		void					FillSecondHalf();

		uint8					m_BufferToFill;
		NFoo::CInputStream*		m_pStream;
		int16*					m_pData[2];
		uint32					m_BufferFillBytes;

		int16*					m_pTempBuffer;
	};
}

#endif
