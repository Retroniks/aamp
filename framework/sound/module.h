// ----------------------------------------------------------------
// File: module.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_MODULE_
#define _FRAMEWORK_MODULE_

#include <framework/func/string.h>
#include <framework/func/staticvector.h>
#include "soundserver.h"
#include "mixer.h"

namespace NFoo
{
	class CInputStream;
}

namespace NFramework
{
	// ----------------------------------------------------------------
	// Name:		AmigaPeriodToHz
	// Description: None
	// ----------------------------------------------------------------
	inline uint32 AmigaPeriodToHz(uint16 Period)
	{
		return uint32(3579545.25f / Period);
	}

	//
	// mod/xm Module
	//
	class CModule
	{
	public:
		enum
		{
			EEffect_Arpeggio,
			EEffect_SlideTo,
			EEffect_SlideUp,
			EEffect_SlideDown,
			EEffect_FineSlideUp,
			EEffect_FineSlideDown,
			EEffect_VolumeSlide,
			EEffect_FineVolumeSlideUp,
			EEffect_FineVolumeSlideDown,
			EEffect_Vibrato,
			EEffect_Tremolo,
			EEffect_SlideTo_VolumeSlide,
			EEffect_Vibrato_VolumeSlide,
			EEffect_Pan,
			EEffect_SampleOffset,
			EEffect_PatternJump,
			EEffect_PatternBreak,
			EEffect_PatternDelay,
			EEffect_PatternRepeat,
			EEffect_SetFineTune,
			EEffect_SetVolume,
			EEffect_SetSpeed,
			EEffect_RetrigNote,
			EEffect_NoteDelay,
			EEffect_NoteCut,

			EPeriodType_Amiga = 0,
			EPeriodType_Linear
		};

		//
		// 16-bit Sample
		//
		class CSample
		{
		public:
			CString						m_Name;
			int8						m_FineTune;
			uint8						m_Volume;
			uint8						m_PlayMode;
			uint16						m_LoopStart;
			uint16						m_LoopEnd;
			TStaticVector<int16>		m_Data;
		};

		//
		// Instrument
		//
		class CInstrument
		{
		public:
			CSample*					GetSampleForNote(int _Note)
			{
				int i = m_SampleTable[_Note];
				return m_Samples[i];
			}

			uint8						m_SampleTable[96];
			TStaticVector<CSample*>		m_Samples;

			TStaticVector<uint8>		m_VolEnvelopePoints;
			TStaticVector<uint8>		m_PanEnvelopePoints;
			uint8						m_VolSustainPoint;
			uint8						m_VolLoopStart;
			uint8						m_VolLoopEnd;
			uint8						m_PanSustainPoint;
			uint8						m_PanLoopStart;
			uint8						m_PanLoopEnd;
			uint16						m_VolFadeout;

			uint8						m_VibType;
			uint8						m_VibSweep;
			uint8						m_VibDepth;
			uint8						m_VibRate;
		};

		//
		// Channel
		//
		class CChannel
		{
		public:
			void						SetSample(CSample *);
			void						Trigg();

			void						Reset();
			void						ProcessEffect(int);
			void						UpdateMixerPeriod(int);
			void						UpdateMixerVolume(int);

			// Effects
			void						InitSlideTo(int _Period, int _Speed);
			void						InitVibrato(int _Speed, int _Depth);
			void						DoSlide(int);
			void						DoSlideTo();
			void						DoVolumeSlide();;
			void						DoVibrato();
			void						DoTremolo();

			CMixerChannel*				m_pMixerChannel;

			int8						m_iInstrument;			// Last used instrument
			CSample*					m_pSample;				// Last used sample
			uint8						m_Note;					// Last played note
			uint8						m_FineTune;				// Finetune (usually same as the samples finetune)
			uint8						m_Volume;
			int16						m_Period;
			int8						m_Effect;
			uint8						m_EffectParam;

			uint16						m_SampleOffset;

		private:

			// Slide To
			uint16						m_SlideTo;
			uint8						m_SlideSpeed;

			// Vibrato
			uint8						m_VibratoSpeed;
			uint8						m_VibratoDepth;
			uint8						m_VibratoPosition;
		};

		//
		// Note
		//
		class CNote
		{
		public:
			uint8						EffectParam() const { return m_EffectParam; }
			uint8						EffectParam0() const { return m_EffectParam >> 4; }
			uint8						EffectParam1() const { return m_EffectParam & 0xF; }

			int16						m_iInstrument;
			int16						m_Note;
			uint8						m_Volume;
			int8						m_Effect;
			uint8						m_EffectParam;
		};

		//
		// Pattern
		//
		class CPattern
		{
		public:
			TStaticVector<CNote>		m_Notes;
			uint8						m_Length;
		};


		CModule();
		~CModule();

		bool							LoadMOD(NFoo::CInputStream &);
		bool							LoadXM(NFoo::CInputStream &);

		void							Reset();
		void							Start();
		void							Stop();
		void							NextPattern();
		void							Player();

		bool							Loaded() const { return m_Loaded; }
		int								TickFrequency() const { return m_TickFrequency; }

	private:
		void							SetBPM(int);
		void							AllocateChannels(int);
		void							ProcessRow();
		void							ProcessEffects();

		//
		bool							m_Loaded;
		CString							m_Name;
		TStaticVector<CInstrument>		m_Instruments;
		TStaticVector<CPattern>			m_Patterns;
		TStaticVector<CChannel>			m_Channels;
		TStaticVector<uint8>			m_PatternOrders;

		int16							m_PatternRepeatStart;
		int16							m_PatternRepeatCount;
		uint8							m_PatternDelay;

		uint8							m_InitialSpeed;
		uint8							m_InitialBPM;

		bool							m_Playing;
		uint16							m_TickFrequency;
		uint8							m_Speed;
		int8							m_Tick;

		int16							m_CurrentRow;
		int16							m_CurrentPattern;
		int16							m_PatternCounter;
		int16							m_SongLength;
	};
}

#endif
