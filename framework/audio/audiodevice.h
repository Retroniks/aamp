// ----------------------------------------------------------------
// File: audiodevice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIODEVICE
#define FRAMEWORK_AUDIODEVICE

#include <framework/base/podarray.h>
#include <framework/base/fixedarray.h>

namespace NFramework
{
	namespace NAudioKit
	{
		class CVoice;
		class CMixerBoard;
		class CMusicCallback;
		struct SAudioDeviceImplData;

		// Audio output format
		enum EFormat
		{
			FMT_INVALID				= 0,
			FMT_STEREO				= 2,
			FMT_SURROUND_5_1		= 5
		};

		// ----------------------------------------------------------------
		// Class:		CMusicCallback
		// Description: Callback for music playback
		// ----------------------------------------------------------------
		class CMusicCallback
		{
		public:
			virtual					~CMusicCallback() 	{ }
			virtual void			PlayTick() 			pure;
			virtual int				GetBPM() 	const   pure;
		};

		// ----------------------------------------------------------------
		// Class:		CAudioDevice
		// Description: None
		// ----------------------------------------------------------------
		class CAudioDevice
		{
		public:
									CAudioDevice();
			virtual					~CAudioDevice();

			bool					StartStream(EFormat Format, int SampleRate);
			bool					StopStream();

			CMixerBoard*			CreateMixerBoard(int NumChannels);
			bool					DestroyMixerBoard(CMixerBoard *);

			void					SetMixVolumeReduction(int Volume)				{ m_MixVolumeReduction = Volume; }
			void					SetMusicCallback(CMusicCallback *);

			EFormat					GetFormat()								const	{ return m_Format; }
			int32					GetSampleRate()							const	{ return m_SampleRate; }
			int32					GetNumberOfChannels()					const;
			int32					GetNumberOfPlayingVoices()				const;
			int32					GetFramesFromTime(int ms)				const;
			int32					GetFramesFromTime(fp32 ms)				const;

		private:
			friend void				MixerCallback(CAudioDevice *, int16 *pOutput, int Frames);

		private:
			int32					m_SampleRate;
			int32					m_MixVolumeReduction;
			EFormat					m_Format;

			CMusicCallback*			m_pMusicCallback;
			SAudioDeviceImplData*	m_pImplData;
			TPodArray<CMixerBoard*>	m_Mixers;
		};

		void MixerCallback(CAudioDevice *, int16 *pOutput, int Frames);
	}
}

#endif
