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
	//
	// Sound Sample
	//
	class CMemorySample
	{
	public:
		CMemorySample();
		~CMemorySample();

		bool					Load(NFoo::CInputStream &);
		void					Play(uint8 _Volume = 128);

		/*
		bool					Stereo()		const	{ return m_Stereo; }
		uint32					Frequency()		const	{ return m_Frequency; }
		uint32					DataLength()	const	{ return m_DataLength; }
		const int16*			Data()			const	{ return m_Data.LinearAddress(); }
		*/

	private:
		bool					m_Stereo;

		CSoundSource			m_SoundSource;
		TStaticVector<int16>	m_Data;
	};
}

#endif
