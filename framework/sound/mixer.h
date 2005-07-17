// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_MIXER_
#define _FRAMEWORK_MIXER_

#include <foo/base/base.h>

namespace NFramework
{
	class CSoundSource;

	//
	// Mixer Channel
	//
	class CMixerChannel
	{
	public:
		CMixerChannel();

		void				SetPosition(uint32);
		void				SetFrequency(uint32);
		void				TriggSound(const CSoundSource &);

		uint8				GetLVolume();
		uint8				GetRVolume();
		void				GetNextMonoData(int16 &);
		void				GetNextStereoData(int16 &, int16 &);
		void				Advance();
		bool				IsPlaying() const;

		void				Enable()	{ m_Enabled = true; }
		void				Disable()	{ m_Enabled = false; }

		volatile bool		m_Enabled;
		volatile bool		m_Stereo;
		volatile bool		m_Reverse;
		volatile int8		m_Panning;			// -64 - 64 where 0 is center
		volatile uint8		m_Volume;			// 0 - 255 where 128 is natural
		volatile uint8		m_PlayMode;
		volatile uint16		m_LoopStart;
		volatile uint16		m_LoopEnd;
		volatile int64		m_Position;
		volatile uint64		m_Speed;

		uint32				m_DataLength;
		const int16*		m_pData;
	};

	//
	// Mixer
	//
	class CMixer
	{
		typedef void		(CMixer::*MixFunc)(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices);

	public:
		bool				Init(int _FormatChannels);
		MixFunc				Mix;

	private:
		void				Mix1Ch(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices);
		void				Mix2Ch(int32 *_pOutput, int _Length, CMixerChannel *_pVoices, int _NumVoices);
	};
}

#endif
