// ----------------------------------------------------------------
// File: audiokit.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_AUDIOKIT
#define FRAMEWORK_AUDIO_AUDIOKIT

#include <foo/func/classregistry.h>
#include <framework/func/vector.h>
#include <framework/func/staticvector.h>
#include "mixer/mixer.h"

namespace NFramework
{
	//
	// Music Module
	//
	class CMusicPlayer
	{
	public:
		virtual ~CMusicPlayer() { }
		virtual void			PlayTick()															pure;
		virtual int				GetBPM()													const	pure;
		virtual bool			IsReady()													const	pure;
		virtual bool			IsPlaying()													const	pure;
	};

	//
	// Audio Kit
	//
	class CAudioKit : public NFoo::NClassRegistry::CClass
	{
	public:	
		//
		// Format
		//
		class CFormat
		{
		public:
			uint8				m_NumChannels;
			uint32				m_SampleRate;
		};

		CAudioKit() : m_Started(false)																{ ms_pInstance = this; }
		virtual ~CAudioKit()																		{ ms_pInstance = 0x0; }

		// virtuals
		virtual bool			Initialize(int SampleRate, int Channels, int BufferLengthMSec)		pure;
		virtual bool			Finalize()															pure;

		// 
		CMixerChunk*			AllocateVoices(int);
		bool					ReleaseVoices(CMixerChunk *);
		void					AttachModule(CMusicPlayer *);

		void					SetPostEffect(CMixerEffect *);
		bool					HasPostEffect()												const;

		void					SetMixVolume(uint8 Bits)											{ m_MixVolume = Bits; }
		fp32					GetMixVolume()												const	{ return m_MixVolume; }
		const CFormat&			GetFormat()													const	{ return m_Format; }
		int32					GetBufferSizeForTime(fp32 ms)								const	{ return int32(m_Format.m_SampleRate * ms / 1000); }
		int						GetNumVoices()												const;

		static CAudioKit*		Create()															{ return (CAudioKit*)NFoo::NClassRegistry::CreateByTag("framework/audiokit"); }
		static CAudioKit&		GetInstance()														{ return *ms_pInstance; }
		static bool				IsCreated()															{ return ms_pInstance != 0x0; }

		void					MixerCallback(int16 *pOutput, uint32 Samples);

	protected:
		bool					m_Started;
		uint8					m_MixVolume;

		CMixer					m_Mixer;
		CFormat					m_Format;
		CMusicPlayer*			m_pModule;

		TStaticVector<int32>	m_MixBuffer;
		TVector<CMixerChunk*>	m_MixerChunks;

#ifdef ENABLE_DSP_EFFECTS
		CMixerEffect*			m_pEffect;
#endif

	private:
		static CAudioKit*		ms_pInstance;
	};
}

#endif
