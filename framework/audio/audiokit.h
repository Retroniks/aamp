// ----------------------------------------------------------------
// File: audiokit.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_AUDIOKIT
#define FRAMEWORK_AUDIO_AUDIOKIT

#include <framework/base/podarray.h>
//#include "mixer/mixer.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CMixer;
		class CMusicCallback;
		struct SAudioDeviceImplData;

		enum EFormat
		{
			FMT_MONO			= 1,
			FMT_STEREO			= 2,
			FMT_SOURROUND_5_1	= 5,
			FMT_INVALID			= -1
		};

		class CMusicCallback
		{
		public:
			virtual ~CMusicCallback() 			{ }
			virtual void	PlayTick() 			pure;
			virtual bool	IsReady() 	const   pure;
			virtual bool	IsPlaying() const   pure;
			virtual int		GetBPM() 	const   pure;
		};

		class CAudioDevice
		{
		public:
			CAudioDevice();
			virtual ~CAudioDevice();

			bool					StartStream(EFormat Format, int SampleRate);
			bool					StopStream();

			CMixer*					CreateMixer(int NumChannels);
			bool					DestroyMixer(CMixer *);

			void					SetOutputBitShift(int Shift)			{ m_OutputBitShift = Shift; }
			void					SetMusicCallback(CMusicCallback *);

			EFormat					GetFormat()						const	{ return m_Format; }
			int32					GetSampleRate()					const	{ return m_SampleRate; }
			int32					GetNumberOfPlayingVoices()		const;
			int32					GetFramesFromTime(int ms)		const;
			int32					GetFramesFromTime(fp32 ms)		const;

		private:
			int32					m_SampleRate;
			int32					m_OutputBitShift;

			EFormat					m_Format;

			TPodArray<CMixer*>		m_Mixers;

			CMusicCallback*			m_pMusicCallback;
			SAudioDeviceImplData*	m_pImplData;
		};
	}
}

#endif
