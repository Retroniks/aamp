// ----------------------------------------------------------------
// File: audiokit.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_AUDIOKIT
#define FRAMEWORK_AUDIO_AUDIOKIT

#include "mixer/mixer.h"

namespace NFramework
{
	class CAudioEngine
	{
	public:
		struct SStreamFormat
		{
		};
	};

	namespace NAudioKit
	{
		// Music Module
		class CMusicPlayer
		{
		public:
			virtual ~CMusicPlayer() { }
			virtual void			PlayTick()															pure;
			virtual bool			IsReady()													const	pure;
			virtual bool			IsPlaying()													const	pure;
			virtual int				GetBPM()													const	pure;
		};

		// Format of the output stream
		class CStreamFormat
		{
		public:
			int8				m_NumChannels;
			int32				m_SampleRate;
		};

		// Functions
		bool					StartStream(int SampleRate, int NumChannels);
		bool					StopStream();

		CMixer*					CreateMixer(int Channels);
		bool					DestroyMixer(CMixer *);

		void					AttachModule(CMusicPlayer *);

		void					SetMixVolume(int Bits);
		void					SetPostEffect(CMixerEffect *);
		bool					HasPostEffect();
		const CStreamFormat&	GetFormat();
		int						GetFramesFromTime(int ms);
		int						GetFramesFromTime(fp32 ms);
		int						GetNumPlayingVoices();

		void					MixerCallback(CInternalMixer *pMixer, CMusicPlayer *pPlayer, int16 *pOutput, int Frames);
	}
}

#endif
