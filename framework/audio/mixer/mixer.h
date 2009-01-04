// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_MIXER
#define FRAMEWORK_AUDIO_MIXER

#include <framework/base/base.h>

#define ENABLE_INTERPOLATION
#define ENABLE_RAMPING
#define ENABLE_ZEROVOL_OPT
#define ENABLE_DSP_EFFECTS
#define MIXER_ENABLE_STATS

namespace NFramework
{
	namespace NAudioKit
	{
		class CMixerEffect;

		//
		// Voice
		//
		class CVoice
		{
			friend class CInternalMixer;

		public:
			enum 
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
			void					SetPlayMode(int p)													{ m_PlayMode = p; }
			void					SetLoopParams(int Start, int End);
			void					SetVolume(int);
			void					SetPan(int);
			void					SetSampleRate(uint32);
			void					SetPosition(uint32);
			void					SetEffect(CMixerEffect *);
			void					SetData(const int16 *pData0, const int16 *pData1, int Length);

			bool					IsEnabled()													const	{ return m_Enabled; }
			bool					IsStereo()													const	{ return m_pData[1] != 0x0; }
			volatile const int16*	GetData(int i)												const	{ return m_pData[i]; }
			int32					GetDataLength()												const	{ return m_DataLength; }
			uint8					GetVolume()													const	{ return m_Volume; }
			int8					GetPan()													const	{ return m_Pan; }
			int32					GetPosition()												const;
			int32					GetOutputLevel();

			// Public User Data
			uint16					m_UserData;

		private:
			void					GetMonoData(int32 &);
			void					GetStereoData(int32 &, int32 &);
			void					Step();

		private:
			volatile bool			m_Enabled;
			volatile bool			m_Reverse;			// True if the sample is playing backwards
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
			uint16					m_LVolume;			// Left volume; Calculated from m_Volume and m_Pan
			uint16					m_RVolume;			// Right volume
			int64					m_ScaledDataLength;	// To avoid divisions/shifts in inner loop
			int64					m_ScaledLoopStart;
			int64					m_ScaledLoopEnd;

#ifdef MIXER_ENABLE_STATS
			volatile int32			m_StatsOutputLevel;
			volatile int32			m_StatsOutputSamples;
#endif

#ifdef ENABLE_RAMPING
			void					EnableRamping();
			void					EnableRetrigRamping();

			bool					m_Ramping;
			uint8					m_RampStep;
			int32					m_LastLOutput;
			int32					m_LastROutput;
#endif

#ifdef ENABLE_DSP_EFFECTS
			CMixerEffect*			m_pEffect;
#endif
		};

		//
		// Mixer
		//
		class CMixer
		{
		public:
			CMixer(int);
			~CMixer();

			void					SetGain(int Gain);
			int						GetGain();

			int						GetNumVoices()												const	{ return m_NumVoices; }
			CVoice&					GetVoice(int i)														{ return m_pVoices[i]; }
			CVoice*					GetVoices()															{ return m_pVoices; }
			int						GetFreeVoice();

		private:
			CMixer(const CMixer &) { }
			void operator = (const CMixer &) { }

			int16					m_NumVoices;
			CVoice*					m_pVoices;
		};

		//
		// Software Mixer
		//
		class CInternalMixer
		{
			typedef void			(CInternalMixer::*MixFunc)(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices);

		public:
			bool					Initialize(int32 SampleRate, int FormatChannels);
			MixFunc					Mix;

		private:
			void					Mix1Ch(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices);
			void					Mix2Ch(int32 *pOutput, int Length, CVoice *pVoices, int NumVoices);
		};
	}
}

#endif
