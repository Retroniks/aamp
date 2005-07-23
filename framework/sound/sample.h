// ----------------------------------------------------------------
// File: sample.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_SAMPLE_
#define _FRAMEWORK_SAMPLE_

#include <foo/base/base.h>
#include <framework/func/staticvector.h>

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
		virtual void Play(uint8 _Volume = 128, int8 _Panning = 0) pure;
		virtual void Poll() { }

		void					SetPan(int8);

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

		void					Play(uint8 _Volume = 128, int8 _Panning = 0);

	private:
		TStaticVector<int16>	m_Data;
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
		void					Play(uint8 _Volume = 128, int8 _Panning = 0);
		void					Poll();

	private:
		uint8					m_BufferToFill;
		NFoo::CInputStream*		m_pStream;
		int16*					m_pData;
		uint32					m_BufferFillBytes;
	};
}

#endif
