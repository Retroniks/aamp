// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_track.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_TRACK
#define FRAMEWORK_MOD_TRACK

#include "mod.h"
#include "mod_replayer.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CVoice;
		class CModReplayer;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CModTrack
		// Description: Mod replayer track
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CModTrack
		{
		public:
			// Abstract functions that should be implemented by a tracker emulation layer
			virtual ~CModTrack() { }

			virtual void				OnReset()									pure;
			virtual void				HandleNote(const CMod::CNote &)			pure;
			virtual void				UpdateEffects(int Tick)						pure;

			virtual int					ComputePeriod(int Note, int FineTune)		pure;
			virtual int					ComputeFrequency(int Period)				pure;
			virtual int					ComputeChannelVolume()						pure;
			virtual int					ComputeChannelPan()							pure;

			// Non-abstract functions
			void						Initialize(CMod *pModule, CModReplayer *pPlayer, CVoice *pVoice, int DefaultPan);
			void						ResetPatternRepeat();
			void						ApplyMixerChanges();
			void						StopSample();

			bool						IsPlaying() 		const;
			CVoice*						GetMixerVoice() 	const;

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
			bool						m_bMuted;

			CMod*						m_pModule;					// Pointer to module
			CModReplayer*				m_pPlayer;					// Pointer to player
			uint8						m_Changes;					// Mixer changes made in a tick (period, volume, pan)

			CMod::CNote					m_Note;						// Current note
			CMod::CSample*				m_pSample;					// Active sample
			CMod::CInstrument*			m_pInstrument;				// Active instrument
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

			CVoice*						m_pMixerVoice;				// Pointer to a internal channel
		};
	}
}

#endif
