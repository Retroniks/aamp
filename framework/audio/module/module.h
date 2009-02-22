// ----------------------------------------------------------------
// File: module.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_MODULE
#define FRAMEWORK_AUDIO_MODULE

#include <framework/base/string.h>

namespace NFramework
{
	// Forward declarations
	class CInputStream;

	namespace NAudioKit
	{
		// Limits
		const int	MOD_MAX_TRACKS				= 32;
		const int	MOD_MAX_ORDERS				= 256;
		const int	MOD_MAX_PATTERNS			= 256;
		const int	MOD_MAX_INSTRUMENTS			= 128;
		const int	MOD_MAX_SAMPLES				= 16;

		// Tracker emulation
		const int	MOD_EMULATION_PT			= 0;		// ProTracker
		const int	MOD_EMULATION_ST3			= 1;		// ScreamTracker 3
		const int	MOD_EMULATION_FT2			= 2;		// FastTracker 2

		// Instrument envelopes
		const int	MOD_ENVELOPE_ON				= 0x1;
		const int	MOD_ENVELOPE_SUSTAIN		= 0x2;
		const int	MOD_ENVELOPE_LOOP			= 0x4;

		// Misc
		const int	MOD_NOTE_KEYOFF				= 0x7F;
		const int	MOD_PLAYMODE_NORMAL			= 0;
		const int	MOD_PLAYMODE_LOOP			= 1;
		const int	MOD_PLAYMODE_PINGPONG		= 2;
		const int	MOD_PATTERNEFFECT_JUMP		= 0;
		const int	MOD_PATTERNEFFECT_LOOP		= 1;
		const int	MOD_PATTERNEFFECT_BREAK		= 2;

		// Optional Module Information
		class CModuleInfo
		{
		public:
			CString						m_Name;
			CString						m_Comment;
			CString						m_TrackerName;
			const char*					m_pFormat;
		};

		// Module File
		class CModule
		{
			friend class CModulePlayer;

		public:
			// Note
			class CNote
			{
			public:
				CNote() : m_Note(-1), m_iInstrument(-1), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0) { }

				uint8					GetEffectParam0()									const	{ return m_EffectParam >> 4; }
				uint8					GetEffectParam1()									const	{ return m_EffectParam & 0xF; }
				bool					IsEmpty()											const;

				int8					m_Note;
				int8					m_iInstrument;

				uint8					m_Effect;
				uint8					m_EffectParam;
				uint8					m_VolumeColumn;

				uint16					m_Index;
			};

			// Pattern
			class CPattern
			{
			public:
				CPattern();
				~CPattern();

				void					Allocate(int NumNotes);
				const CNote&			GetNote(int Index);

				CNote*					m_pNotes;
				uint16					m_NumNotes;
				uint16					m_Length;
			};

			// 16-bit Sample
			class CSample
			{
			public:
				CSample();
				~CSample();

				void					Prepare();
				bool					AllocateData();

				bool					m_bValid;
				int8					m_RelativeNote;
				int32					m_FineTune;			// Value depends on mod type
				uint8					m_Pan;				// 0 - 255
				uint8					m_Volume;			// 0 - 64
				uint8					m_PlayMode;			// Normal, Loop, Ping-Pong Loop
				uint32					m_LoopStart;
				uint32					m_LoopEnd;
				uint32					m_NumSamples;
				int16*					m_pData;
			};

			// Instrument
			class CInstrument
			{
			public:
				CInstrument();
				~CInstrument();

				void					Prepare();
				void					AllocateSamples(int n);
				void					DestroySamples();

				CSample&				GetSampleRef(int i)											{ return m_pSamples[i]; }
				CSample*				GetSamplePtr(int i)											{ return &m_pSamples[i]; }
				CSample*				GetSampleForNote(int Note)									{ return &m_pSamples[m_SampleTable[Note]]; }
				int						GetNumSamples()												{ return m_NumSamples; }
				bool					IsValidSample(int i)								const	{ return i >= 0 && i < m_NumSamples; }
				bool					HasVolumeEnvelope()									const	{ return m_VolEnvelopeFlags & MOD_ENVELOPE_ON; }
				bool					HasPanningEnvelope()								const	{ return m_PanEnvelopeFlags & MOD_ENVELOPE_ON; }

			public:
				bool					m_bValid;
				uint8					m_SampleTable[96];

				// Envelopes
				uint8					m_VolEnvelopeFlags;
				uint8*					m_pVolEnvelopeTable;
				uint16					m_VolEnvelopeTableSize;
				uint16					m_VolSustainPoint;
				uint16					m_VolLoopStart;
				uint16					m_VolLoopEnd;

				uint8					m_PanEnvelopeFlags;
				uint8*					m_pPanEnvelopeTable;
				uint16					m_PanEnvelopeTableSize;
				uint16					m_PanSustainPoint;
				uint16					m_PanLoopStart;
				uint16					m_PanLoopEnd;

				// Fade Out
				uint16					m_FadeOut;

				// Vibrato
				uint8					m_VibType;
				uint8					m_VibSweep;
				uint8					m_VibDepth;
				uint8					m_VibRate;

			private:
				uint8					m_NumSamples;
				CSample*				m_pSamples;
			};

			friend class				CTrack;

		public:
			CModule();
			~CModule();

			void						CleanUp();
			bool						Load(CInputStream &, CModuleInfo * = 0x0);	// Loads any supported format

			// Access 
			bool						IsReady()											const	{ return m_bReady; }
			bool						HasFormatFlag(int f)								const	{ return (m_FormatFlags & f) != 0; }
			int							GetNumTracks()										const	{ return m_NumTracks; }
			int							GetNumOrders()										const	{ return m_NumOrders; }
			CInstrument&				GetInstrumentRef(int i)										{ return m_pInstruments[i]; }

		private:
			void						Prepare();
			bool						IsValidNote(int iInst, int Note)					const;
			bool						IsValidInstrument(int iInst)						const;

			void						AllocatePatterns(int n);
			void						AllocateInstruments(int n);

			bool						LoadMOD(CInputStream &, CModuleInfo * = 0x0);	// Loads a .mod module
			bool						LoadMTM(CInputStream &, CModuleInfo * = 0x0);	// Loads a .mtm module
			bool						LoadS3M(CInputStream &, CModuleInfo * = 0x0);	// Loads a .s3m module
			bool						LoadXM (CInputStream &, CModuleInfo * = 0x0);	// Loads a .xm module

		private:
			bool						m_bReady;							// If loaded
			uint16						m_FormatFlags;						// Format specific flags
			uint8						m_PlayerEmulation;					// Player emulation
			uint8						m_InitialSpeed;						// Initial Speed
			uint8						m_InitialBPM;						// Initial BPM
			uint8						m_InitialGlobalVolume;				// 0 - 64
			uint8						m_InitialPan[MOD_MAX_TRACKS];		// Pan settings for all tracks
			uint8						m_PatternOrders[MOD_MAX_ORDERS];	// Pattern orders
			uint8						m_NumTracks;						// Number of tracks/channels
			uint8						m_NumInstruments;					// Number of instruments
			uint16						m_NumOrders;						// Number of pattern orders (song length)
			uint16						m_NumPatterns;						// Number of patterns
			uint16						m_RestartPosition;					// Restart position when looping

			CPattern*					m_pPatterns;
			CInstrument*				m_pInstruments;
		};
	}
}

#endif
