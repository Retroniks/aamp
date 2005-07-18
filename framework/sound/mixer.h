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
		friend class		CMixer;

	public:
		CMixerChannel();
		void				TriggSound(const CSoundSource &);

		void				Enable()																{ m_Enabled = true; }
		void				Disable()																{ m_Enabled = false; }
		void				SetStereo(bool b)														{ m_Stereo = b; }
		void				SetPlayMode(int p)														{ m_PlayMode = p; }
		void				SetLoopStart(int l)														{ m_LoopStart = l; }
		void				SetLoopEnd(int l)														{ m_LoopEnd = l; }
		void				SetData(int16 *_pData, int _Length)										{ m_pData = _pData; m_DataLength = _Length; }
		void				ResetPosition()															{ m_Position = 0; }
		bool				IsEnabled()														const	{ return m_Enabled; }

		void				SetPosition(uint32);
		void				SetFrequency(uint32);
		void				SetVolume(int);
		void				SetPan(int);

		void				ReadMonoData(int16 &);
		void				ReadStereoData(int16 &, int16 &);
		void				Advance();

	private:
		int32				GetDataPosition();

		volatile bool		m_Enabled;
		volatile bool		m_Stereo;
		volatile bool		m_Reverse;
		volatile int8		m_Pan;				// -64 - 64 where 0 is center
		volatile uint8		m_Volume;			// 0 - 255 where 128 is natural
		volatile uint8		m_PlayMode;
		volatile uint16		m_LoopStart;
		volatile uint16		m_LoopEnd;
		volatile int64		m_Position;
		volatile uint64		m_Speed;

		uint32				m_DataLength;
		const int16*		m_pData;

		//
		volatile uint8		m_LVolume;
		volatile uint8		m_RVolume;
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
