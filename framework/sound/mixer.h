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
		void				Enable();
		void				Disable();
		void				TriggSound(const CSoundSource &);

		void				SetStereo(bool b)														{ m_Stereo = b; }
		void				SetPlayMode(int p)														{ m_PlayMode = p; }
		void				SetLoopStart(int l)														{ m_LoopStart = l; }
		void				SetLoopEnd(int l)														{ m_LoopEnd = l; }
		void				SetData(int16 *_pData, int _Length)										{ m_pData = _pData; m_DataLength = _Length; }
		void				SetPosition(uint32);
		void				SetFrequency(uint32);
		void				SetVolume(int);
		void				SetPan(int);

		void				ResetPosition()															{ m_Position = 0; }
		bool				IsEnabled()														const	{ return m_Enabled; }
		
		inline void			ReadMonoData(int16 &);
		inline void			ReadStereoData(int16 &, int16 &);
		inline int32		GetDataPosition();
		inline void			Advance();

	private:
		bool				m_Enabled;
		bool				m_Stereo;			// True if the data is stereo data
		bool				m_Reverse;			// True if the samples is playing backwards
		int8				m_Pan;				// -64 - 64 where 0 is center
		uint8				m_Volume;			// 0 - 255 where 128 is natural
		uint8				m_PlayMode;			// Normal, Loop, Ping-Pong Loop
		int32				m_LoopStart;
		int32				m_LoopEnd;
		int64				m_Position;
		int64				m_Speed;
        
        // Echo
        bool				m_Echo;
        uint8				m_EchoCount;
        uint8				m_EchoDecay;
        uint32				m_EchoTime;

        // Data
		uint32				m_DataLength;
		const int16*		m_pData;

		// Internal
		uint8				m_LVolume;			// Left volume; Calculated from m_Volume and m_Pan
		uint8				m_RVolume;			// Right volume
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
