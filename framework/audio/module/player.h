// ----------------------------------------------------------------
// File: player.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_PLAYER
#define FRAMEWORK_AUDIO_PLAYER

#include <framework/audio/audiodevice.h>
#include "module.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CTrack;

		// Module Player
		class CModulePlayer : public CMusicCallback
		{
		public:
			friend class CTrack;

		public:
			CModulePlayer(CAudioDevice *);
			~CModulePlayer();

			// Play control
			void			StartPlayback(CModule &, bool bLooped);				// Start playing
			void			StopPlayback();										// Stop playing
			void			PausePlayback();									// Toggle pause on/off
			void			JumpToNextPattern();								// Jump to next pattern

			// Player core
			void			PlayTick();											// Player code

			// Inlines
			void			SetBPM(int BPM)												{ m_BPM = BPM; }
			void			SetMasterVolume(uint8 Volume)								{ m_MasterVolume = Volume; }

			bool			IsReady()											const	{ return m_pModule && m_pModule->IsReady(); }
			bool			IsPlaying()											const	{ return m_bPlaying; }
			int				GetBPM()											const	{ return m_BPM; }
			int				GetCurrentRow()										const	{ return m_CurrentRow; }
			int				GetCurrentPosition()								const	{ return m_CurrentPosition; }
			int				GetCurrentPatternLength()							const	{ return m_pModule->m_pPatterns[m_CurrentPattern].m_Length; }
			CMixerBoard*	GetMixerBoard()												{ return m_pMixer; }

		private:
			void			AllocateTracks();
			void			ReleaseTracks();
			void			AllocateInternalChannels();
			void			ReleaseInternalChannels();

			void			ProcessRow();
			void			ProcessEffects();
			void			ProcessInstrument();

			bool			IsLastPattern()										const;

		private:
			bool			m_bLooped : 1;
			bool			m_bPlaying : 1;

			// Player variables
			uint8			m_Speed;					// Song Speed
			uint16			m_BPM;						// Tempo
			uint8			m_Tick;						// Current Tick
			uint8			m_MasterVolume;				// 0 - 64
			uint8			m_GlobalVolume;				// 0 - 64
			int16			m_CurrentRow;				// Pattern Row
			int16			m_CurrentPattern;			// Current Pattern
			int16			m_CurrentPosition;			// Current Position in m_PatternOrders

			// Pattern Effects
			int8			m_PatternEffect;
			uint16			m_PatternEffectParam;
			uint8			m_PatternDelay;				// Current Pattern Delay        

			CModule*		m_pModule;					// Current module
			CTrack*			m_Tracks[MOD_MAX_TRACKS];	// All tracks
			uint8			m_NumTracks;				// Number of tracks allocated

			// Internal
			CMixerBoard*	m_pMixer;
			CAudioDevice* 	m_pAudioDevice;
		};
	}
}

#endif
