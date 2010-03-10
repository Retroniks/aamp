// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_MIXER
#define FRAMEWORK_AUDIO_MIXER

#include <framework/base/base.h>
#include <framework/base/array.h>
#include <framework/audio/audiodevice.h>

#define MIXER_INTERPOLATION
#define MIXER_VOLUME_RAMPING
#define MIXER_ZEROVOL_OPT
#define MIXER_DSP
#define MIXER_STATISTICS

namespace NFramework
{
	class CMixerDSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVoice
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVoice
	{
		friend class CAudioDevice;
		friend class CSoftwareMixer;

	public:
		enum EPlayMode
		{
			PLAYMODE_NORMAL	= 0,
			PLAYMODE_LOOP,
			PLAYMODE_PINGPONG
		};

		CVoice();
		~CVoice();

		void					Enable();
		void					Disable();
		void					ForceDisable();

		void					ResetPosition();
		void					SetPlayMode(EPlayMode p)											{ m_PlayMode = p; }
		void					SetLoopParams(int Start, int End);
		void					SetVolume(int);
		void					SetPan(int);
		void					SetSampleRate(uint32);
		void					SetPosition(uint32);
		void					SetEffect(CMixerDSP *);
		void					SetData(const int16 *pData0, const int16 *pData1, int Length);

		bool					IsEnabled()													const	{ return m_bEnabled; }
		bool					IsStereo()													const	{ return m_pData[1] != 0x0; }
		volatile const int16*	GetData(int i)												const	{ return m_pData[i]; }
		int32					GetDataLength()												const	{ return m_DataLength; }
		uint8					GetVolume()													const	{ return m_Volume; }
		int8					GetPan()													const	{ return m_Pan; }
		int32					GetPosition()												const;
		int32					GetOutputLevel();

	private:
		void					GetMonoData(int32 &);
		void					GetStereoData(int32 &, int32 &);
		void					Step();

	private:
		volatile bool			m_bEnabled;
		volatile bool			m_bReverse;			// True if the sample is playing backwards
		volatile int8			m_Pan;				// -64 - 64, 0 = center
		volatile uint8			m_Volume;			// 0 - 255, 128 = natural
		volatile uint8			m_PlayMode;			// Normal, Loop, Ping-Pong Loop
		volatile int32			m_LoopStart;
		volatile int32			m_LoopEnd;
		volatile int64			m_Position;
		volatile int32			m_Speed;
		volatile uint32			m_DataLength;
		volatile const int16*	m_pData[2];

		// Internal
		uint16					m_VolumeL;			// Left volume; Calculated from m_Volume and m_Pan
		uint16					m_VolumeR;			// Right volume
		int64					m_ScaledDataLength;	// To avoid divisions/shifts in inner loop
		int64					m_ScaledLoopStart;
		int64					m_ScaledLoopEnd;

#ifdef MIXER_STATISTICS
		volatile uint64			m_StatsOutputLevel;
		volatile uint16			m_StatsOutputSamples;
#endif

#ifdef MIXER_VOLUME_RAMPING
		void					EnableRamping();
		void					EnableRetrigRamping();

		bool					m_bRamping;
		uint8					m_RampStep;
		int32					m_LastLOutput;
		int32					m_LastROutput;
#endif

#ifdef MIXER_DSP
		CMixerDSP*				m_pDSP;
#endif

		static CSoftwareMixer*	ms_pMixer;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVoicePool
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVoicePool
	{
		F_CLASS_COPYPROTECT(CVoicePool);

	public:
		CVoicePool(int nVoices);
		~CVoicePool();

		void					SetDSP(CMixerDSP *);
		void					SetGain(int Gain);

		int						GetGain()													const	{ return m_Gain; }
		int						GetNumberOfVoices()											const	{ return m_nVoices; }
		int						GetNumberOfPlayingVoices()									const;
		CVoice&					GetVoice(int i)														{ return m_pVoices[i]; }
		CVoice*					GetVoiceArray()														{ return m_pVoices; }
		int						GetFreeVoiceIndex();

	private:
		int16					m_Gain;
		int16					m_nVoices;
		CVoice*					m_pVoices;

#ifdef MIXER_DSP
		CMixerDSP*				m_pDSP;
#endif
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSoftwareMixer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSoftwareMixer
	{
		typedef void (CSoftwareMixer::*MixFunction)(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices);

	public:
		CSoftwareMixer();
		~CSoftwareMixer();

		void Init(CAudioDevice *, int nSamples);

	private:
		void MixStereo(int32 *pOutput, int Length, CVoice *pVoices, int nVoices);

	public:
		uint64 m_SampleRateFactor;
		MixFunction m_pfnMixFunction;
		TArrayPOD<int32> m_MixBuffer;
	};
}

#endif
