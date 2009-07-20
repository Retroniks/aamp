// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_replayer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MOD_REPLAYER
#define FRAMEWORK_MOD_REPLAYER

#include <framework/audio/audiodevice.h>
#include "mod.h"

namespace NFramework
{
	namespace NAudioKit
	{
		class CModTrack;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CModReplayer
		// Description: Module replayer main class
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CModReplayer : public CMusicCallback
		{
		public:
			friend class CModTrack;

		public:
			CModReplayer(CAudioDevice *);
			~CModReplayer();

			// Play control
			void			StartPlayback(CMod *, bool bLooped);				// Start playing
			void			StopPlayback();										// Stop playing
			void			PausePlayback();									// Toggle pause on/off
			void			JumpToNextPattern();								// Jump to next pattern

			// Player core
			void			PlayTick();											// Player code

			// Inlines
			void			SetBPM(int BPM)												{ m_BPM = BPM; }
			void			SetMasterVolume(uint8 Volume)								{ m_MasterVolume = Volume; }

			bool			IsReady()											const	{ return m_pMod && m_pMod->IsReady(); }
			bool			IsPlaying()											const	{ return m_bPlaying; }
			int				GetBPM()											const	{ return m_BPM; }
			int				GetCurrentRow()										const	{ return m_CurrentRow; }
			int				GetCurrentPosition()								const	{ return m_iCurrentPosition; }
			int				GetCurrentPatternLength()							const	{ return m_pMod->m_pPatterns[m_iCurrentPattern].m_Length; }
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
			int16			m_iCurrentPattern;			// Current Pattern
			int16			m_iCurrentPosition;			// Current Position in m_PatternOrders

			// Pattern Effects
			int8			m_PatternEffect;
			uint16			m_PatternEffectParam;
			uint8			m_PatternDelay;				// Current Pattern Delay        

			CMod*			m_pMod;						// Current module
			CModTrack*		m_Tracks[MOD_MAX_TRACKS];	// All tracks
			uint8			m_nTracks;					// Number of tracks allocated

			// Internal
			CMixerBoard*	m_pMixer;
			CAudioDevice* 	m_pAudioDevice;
		};
	}
}

#endif
