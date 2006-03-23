// ----------------------------------------------------------------
// File: audioserver.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SOUND_AUDIOSERVER
#define FRAMEWORK_SOUND_AUDIOSERVER

#include <foo/func/classregistry.h>
#include <framework/func/vector.h>
#include <framework/func/staticvector.h>
#include "mixer/mixer.h"

namespace NFramework
{
	//
	// Music Module
	//
	class CMusicModule
	{
	public:
		virtual void	Start()					pure;
		virtual void	Player()				pure;
		virtual bool	IsReady()		const	pure;
		virtual bool	IsPlaying()		const	pure;
		virtual int		GetBPM()		const	pure;
	};

	//
	// Audio Server
	//
	class CAudioServer : public NFoo::NClassRegistry::CClass
	{
	public:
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

		CAudioServer() : m_Started(false)															{ ms_pInstance = this; }
		virtual ~CAudioServer()																		{ ms_pInstance = 0x0; }

		// virtuals
		virtual bool					Start(int SampleRate, int FormatChannels, int BufferSize)	pure;
		virtual bool					Halt()														pure;
		virtual fp32					GetCPULoad()										const	pure;

		// 
		CMixerChunk*					AllocateVoices(int);
		bool							ReleaseVoices(CMixerChunk *);
		void							AttachModule(CMusicModule *);
		
		void							SetPostEffect(CMixerEffect *);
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

		CMusicModule*					m_pModule;
		TVector<CMixerChunk*>			m_MixerChunks;

#ifdef ENABLE_DSP_EFFECTS
		CMixerEffect*					m_pEffect;
#endif

	private:
		static CAudioServer*			ms_pInstance;
	};
}

#endif
