// ----------------------------------------------------------------
// File: audioserver.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIOSERVER
#define FRAMEWORK_AUDIOSERVER

#include <foo/func/classregistry.h>
#include <framework/func/vector.h>
#include <framework/func/staticvector.h>
#include "mixer/mixer.h"

namespace NFramework
{
	//
	// Music Module
	//
	class IMusicModule
	{
	public:
		virtual void	Start()					pure;
		virtual void	Player()				pure;
		virtual bool	IsReady()		const	pure;
		virtual bool	IsPlaying()		const	pure;
		virtual int		GetBPM()		const	pure;
	};

	//
	// Sound
	//
	class CSound
	{
	public:
		CSound();

		uint8			m_Volume;
		int8			m_Pan;
		uint32			m_SampleRate;
		uint8			m_PlayMode;
		uint32			m_LoopStart;
		uint32			m_LoopEnd;
		int8			m_Channel;

		uint32			m_DataLength;
		const int16*	m_pData[2];
	};

	//
	// Audio Server
	//
	class CAudioServer : public NFoo::NClassRegistry::CClass
	{
	public:
		enum 
		{
			EPlayMode_Normal	= 0,
			EPlayMode_Loop,
			EPlayMode_PingPong
		};

		//
		// Sound Format
		//
		class CSoundFormat
		{
		public:
			uint8						m_FormatChannels;
			uint32						m_SampleRate;
			uint16						m_BufferSize;
		};

		//
		// Voice Lump
		//
		class CVoiceLump
		{
		public:
			int16						GetFreeChannel();
			CMixerVoice*				QuickTriggSound(const CSound &);

			TStaticVector<CMixerVoice>	m_Voices;
		};

		CAudioServer() : m_Started(false)															{ ms_pInstance = this; }
		virtual ~CAudioServer()																		{ ms_pInstance = 0x0; }

		// virtuals
		virtual bool					Start(int SampleRate, int FormatChannels, int BufferSize)	pure;
		virtual bool					Halt()														pure;
		virtual fp32					GetCPULoad()										const	pure;

		// 
		CVoiceLump*						AllocateVoices(int16);
		bool							ReleaseVoices(CVoiceLump *);
		void							AttachModule(IMusicModule *);
		
		void							SetPostEffect(IMixerEffect *);
		void							SetMixerVolume(uint8 MixerVolume)							{ m_MixerVolume = MixerVolume; }
		fp32							GetMixerVolume()									const	{ return m_MixerVolume; }
		int32							GetBufferSizeForTime(fp32 ms)						const	{ return int32(m_SoundFormat.m_SampleRate * ms / 1000); }
		const CSoundFormat&				GetSoundFormat()									const	{ return m_SoundFormat; }
		int								GetNumVoices()										const;

		static CAudioServer&			GetInstance()												{ return *ms_pInstance; }
		static CAudioServer*			Create()													{ return (CAudioServer*)NFoo::NClassRegistry::CreateByTag("framework/audioserver"); }

		void							MixerCallback(int16 *pOutput, uint32 Samples);

	protected:
		bool							m_Started;
		uint8							m_MixerVolume;
		CSoundFormat					m_SoundFormat;
		CMixer							m_Mixer;
		TStaticVector<int32>			m_MixBuffer;

		IMusicModule*					m_pModule;
		TVector<CVoiceLump*>			m_VoiceLumps;

#ifdef ENABLE_DSP_EFFECTS
		IMixerEffect*					m_pEffect;
#endif

	private:
		static CAudioServer*			ms_pInstance;
	};
}

#endif
