// ----------------------------------------------------------------
// File: track.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_TRACK
#define FRAMEWORK_AUDIO_TRACK

#include "module.h"
#include "player.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CMixerVoice;
		class CModulePlayer;

		// A track in the player
		class CTrack
		{
		public:
			// Abstract functions that should be implemented by a tracker emulation layer
			virtual ~CTrack() { }

			virtual void				OnReset()													pure;
			virtual void				HandleNote(const CModule::CNote &)							pure;
			virtual void				UpdateEffects(int Tick)										pure;

			virtual int					ComputePeriod(int Note, int FineTune)						pure;
			virtual int					ComputeFrequency(int Period)								pure;
			virtual int					ComputeChannelVolume()										pure;
			virtual int					ComputeChannelPan()											pure;

			// Non-abstract functions
			void						Initialize(CModule *pModule, CModulePlayer *pPlayer, CMixerVoice *pVoice, int DefaultPan);
			void						ResetPatternRepeat();
			void						ApplyMixerChanges();
			void						StopSample();

			bool						IsPlaying()											const	{ return m_pMixerVoice->IsEnabled(); }
			CMixerVoice*				GetMixerVoice()										const	{ return m_pMixerVoice; }

		protected:
			enum
			{
				CHANGE_PERIOD			= 0x1,
				CHANGE_VOLUME			= 0x2,
				CHANGE_PAN				= 0x4,
				CHANGE_RETRIG			= 0x8,
			};

			void						Reset();

			void						SetPeriod(int);
			void						SetPeriodAdd(int);
			void						SetVolume(int);
			void						SetVolumeAdd(int);
			void						SetPan(int);
			void						SetTrigPosition(int Position)								{ m_TrigPosition = Position; }

			// Player Access
			void						SetPlayerBPM(int BPM)										{ m_pPlayer->m_BPM = BPM; }
			void						SetPlayerSpeed(int Speed)									{ m_pPlayer->m_Speed = Speed; }
			void						SetPlayerPatternEffect(int v)								{ m_pPlayer->m_PatternEffect = v; }
			void						SetPlayerPatternEffectParam(int v)							{ m_pPlayer->m_PatternEffectParam = v; }
			void						SetPlayerPatternDelay(int v)								{ m_pPlayer->m_PatternDelay = v; }
			void						SetPlayerGlobalVolume(int v);
			int							GetPlayerGlobalVolume()								const	{ return m_pPlayer->m_GlobalVolume; }
			int							GetPlayerCurrentRow()								const	{ return m_pPlayer->m_CurrentRow; }		
			int							GetPlayerSpeed()									const	{ return m_pPlayer->m_Speed; }		
			int							GetPlayerTick()										const	{ return m_pPlayer->m_Tick; }		

			void						ReportChange(int b)											{ m_Changes |= b; }
			bool						IsValidNote(int iInst, int Note)					const	{ return m_pModule->IsValidNote(iInst, Note); }
			bool						IsValidInstrument(int iInst)						const	{ return m_pModule->IsValidInstrument(iInst); }

			// Flags
			bool						m_Muted;

			CModule*					m_pModule;					// Pointer to module
			CModulePlayer*				m_pPlayer;					// Pointer to player
			uint8						m_Changes;					// Mixer changes made in a tick (period, volume, pan)

			CModule::CNote				m_Note;						// Current note
			CModule::CSample*			m_pSample;					// Active sample
			CModule::CInstrument*		m_pInstrument;				// Active instrument
			uint8						m_PrevEffect;
			uint8						m_PrevEffectParam;
			int16						m_iInstrument;				// Last instrument number
			int16						m_NoteNumber;				// Last played note number
			int16						m_Period;					// Current channel period
			int8						m_Volume;					// Current channel volume (0 - 64)
			uint8						m_Pan;						// Current channel pan (0 - 255)

			uint16						m_FadeOutVolume;			// 0x0 - 0x8000
			int8						m_VolumeAdd;				// Used by effects (tremolo)
			int16						m_PeriodAdd;				// Used by effects (vibrato & arpeggio)
			int16						m_PeriodInstAdd;			// Used by instrument auto-vibrato

			int16						m_PatternRepeatStart;
			int16						m_PatternRepeatCount;

		private:
			int32						m_TrigPosition;

			CMixerVoice*				m_pMixerVoice;				// Pointer to a internal channel
		};
	}
}

#endif
