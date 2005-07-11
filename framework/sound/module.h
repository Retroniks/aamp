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
			EEffect_Arpeggio			= 0x0,
			EEffect_SlideUp				= 0x1,
			EEffect_SlideDown			= 0x2,
			EEffect_SlideTo				= 0x3,
			EEffect_Vibrato				= 0x4,
			EEffect_SlideTo_VolumeSlide	= 0x5,
			EEffect_Vibrato_VolumeSlide	= 0x6,
			EEffect_Tremolo				= 0x7,
			EEffect_Pan					= 0x8,
			EEffect_SampleOffset		= 0x9,
			EEffect_VolumeSlide			= 0xA,
			EEffect_PatternJump			= 0xB,
			EEffect_SetVolume			= 0xC,
			EEffect_PatternBreak		= 0xD,
			EEffect_PatternRepeat		= 0x6,
			EEffect_Extended			= 0xE,
			EEffect_SetSpeed			= 0xF,

			EDummy
		};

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

		class CChannel
		{
		public:
			void						Reset();
			void						ProcessEffect(int);
			void						UpdatePeriod(int);
			void						TriggSample(CSample &);

			// Effects
			void						InitSlideTo(int _Period, int _Speed);
			void						InitVibrato(int _Speed, int _Depth);
			void						DoSlide(int);
			void						DoSlideTo();
			void						DoVolumeSlide();;
			void						DoVibrato();
			void						DoTremolo();

			CMixerChannel*				m_pMixerChannel;

			int8						m_Instrument;
			uint8						m_Note;
			uint8						m_FineTune;
			uint8						m_Volume;
			int16						m_Period;
			int8						m_Effect;
			uint8						m_EffectParam;

		private:
			// Slide To
			uint16						m_SlideTo;
			uint8						m_SlideSpeed;

			// Vibrato
			uint8						m_VibratoSpeed;
			uint8						m_VibratoDepth;
			uint8						m_VibratoPosition;
		};

		class CNote
		{
		public:
			uint8						EffectParam() const { return m_EffectParam; }
			uint8						EffectParam0() const { return m_EffectParam >> 4; }
			uint8						EffectParam1() const { return m_EffectParam & 0xF; }

			int8						m_Instrument;
			int16						m_Note;
			int8						m_Effect;
			uint8						m_EffectParam;
		};

		class CPattern
		{
		public:
			TStaticVector<CNote>		m_Notes;
			uint8						m_Length;
		};


		CModule();
		~CModule();

		bool							Load(NFoo::CInputStream &);
		void							Reset();
		void							Start();
		void							Stop();
		void							NextPattern();
		void							Player();
		
		int								TickFrequency() const { return m_TickFrequency; }

	private:
		void							SetBPM(int);
		void							ProcessTick();
		void							ProcessEffects();
		void							HandleEffects();

		//
		CString							m_Name;
		TStaticVector<CSample>			m_Samples;
		TStaticVector<CPattern>			m_Patterns;
		TStaticVector<CChannel>			m_Channels;
		TStaticVector<uint8>			m_PatternOrders;

		int16							m_PatternRepeatStart;
		int16							m_PatternRepeatCount;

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
