// ----------------------------------------------------------------
// File: player.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_PLAYER
#define FRAMEWORK_AUDIO_PLAYER

#include <framework/audio/audiokit.h>
#include "module.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CTrack;

		// Module Player
		class CModulePlayer : public CMusicPlayer
		{
		public:
			friend class CTrack;

		public:
			CModulePlayer();
			~CModulePlayer();

			// Play control
			void							Start(CModule &, bool Looped);						// Start playing
			void							Stop();												// Stop playing
			void							TooglePause();										// Toggle pause on/off
			void							JumpToNextPattern();								// Jump to next pattern

			// Player core
			void							PlayTick();											// Player code

			// Inlines
			void							SetMasterVolume(uint8 Volume)								{ m_MasterVolume = Volume; }

			bool							IsReady()											const	{ return m_pModule && m_pModule->IsReady(); }
			bool							IsPlaying()											const	{ return m_Playing; }
			int								GetBPM()											const	{ return m_BPM; }
			int								GetCurrentRow()										const	{ return m_CurrentRow; }
			int								GetCurrentPosition()								const	{ return m_CurrentPosition; }
			int								GetCurrentPatternLength()							const	{ return m_pModule->m_pPatterns[m_CurrentPattern].m_Length; }
			CMixer*							GetMixer()													{ return m_pMixer; }

		private:
			void							AllocateTracks();
			void							ReleaseTracks();
			void							AllocateInternalChannels();
			void							ReleaseInternalChannels();

			void							ProcessRow();
			void							ProcessEffects();
			void							ProcessInstrument();

			bool							IsLastPattern()										const;

		private:
			bool							m_Playing : 1;
			bool							m_Looped : 1;

			// Player variables
			uint8							m_Speed;				// Song Speed
			uint16							m_BPM;					// Tempo
			uint8							m_Tick;					// Current Tick
			uint8							m_MasterVolume;			// 0 - 64
			uint8							m_GlobalVolume;			// 0 - 64
			int16							m_CurrentRow;			// Pattern Row
			int16							m_CurrentPattern;		// Current Pattern
			int16							m_CurrentPosition;		// Current Position in m_PatternOrders

			// Pattern Effects
			int8							m_PatternEffect;
			uint16							m_PatternEffectParam;
			uint8							m_PatternDelay;			// Current Pattern Delay        

			CModule*						m_pModule;				// Current module
			CTrack*							m_Tracks[MAX_TRACKS];	// All tracks
			uint8							m_NumTracks;			// Number of tracks allocated

			// Internal
			CMixer*							m_pMixer;
		};
	}
}

#endif
