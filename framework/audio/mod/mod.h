// ----------------------------------------------------------------
// File: mod.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/container/string.h>
#include <framework/base/container/staticstring.h>

class FInputStream;

enum
{
	// Limits
	MOD_MAX_TRACKS				= 32,
	MOD_MAX_ORDERS				= 256,
	MOD_MAX_PATTERNS			= 256,
	MOD_MAX_INSTRUMENTS			= 128,
	MOD_MAX_SAMPLES				= 16,

	// Tracker emulation
	MOD_EMULATION_PT			= 0,		// ProTracker
	MOD_EMULATION_ST3			= 1,		// ScreamTracker 3
	MOD_EMULATION_FT2			= 2,		// FastTracker 2

	// Instrument envelopes
	MOD_ENVELOPE_ON				= 0x1,
	MOD_ENVELOPE_SUSTAIN		= 0x2,
	MOD_ENVELOPE_LOOP			= 0x4,

	// Misc
	MOD_NOTE_KEYOFF				= 0x7F,
	MOD_PLAYMODE_NORMAL			= 0,
	MOD_PLAYMODE_LOOP			= 1,
	MOD_PLAYMODE_PINGPONG		= 2,
	MOD_PATTERNEFFECT_JUMP		= 0,
	MOD_PATTERNEFFECT_LOOP		= 1,
	MOD_PATTERNEFFECT_BREAK		= 2,
	MOD_RATE_PAL				= 3546894,
	MOD_RATE_NTSC				= 3579545,

	// Mixer changes
	MOD_MIXERCHANGE_PERIOD		= F_BIT(0),
	MOD_MIXERCHANGE_VOLUME		= F_BIT(1),
	MOD_MIXERCHANGE_PANNING		= F_BIT(2),
	MOD_MIXERCHANGE_RETRIG		= F_BIT(3),
	MOD_MIXERCHANGE_STOP		= F_BIT(4),

	// Player flags
	MOD_FLOWFLAG_LOOP			= F_BIT(0),	// Rewind the song to the restart position when reached the end
	MOD_FLOWFLAG_NOJUMPBACK		= F_BIT(1), // Don't allow song to jump back in the pattern orders table
};

// ----------------------------------------------------------------
// Class:		FMODInfo
// Description: Optional Module Information
// ----------------------------------------------------------------
class FMODInfo
{
public:
	FString						m_Name;
	FString						m_Comment;
	FString						m_TrackerName;
	FStaticString				m_Format;
};

// ----------------------------------------------------------------
// Class:		FMODSong
// Description: Mod container object
// ----------------------------------------------------------------
class FMODSong : public FClass
{
	friend class FMODReplayer;

	F_CLASS_DECLARE(FMODSong, FClass);

public:
	// Note
	class LNote
	{
	public:
		LNote() : m_Note(-1), m_iInstrument(-1), m_Effect(0), m_EffectParam(0), m_VolumeColumn(0) { }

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
	class LPattern
	{
	public:
		LPattern();
		~LPattern();

		void					Allocate(int nNotes);
		const LNote&			GetNote(int Index);

		LNote*					m_pNotes;
		uint16					m_nNotes;
		uint16					m_Length;
	};

	// 16-bit Sample
	class LSample
	{
	public:
		LSample();
		~LSample();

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
		uint32					m_nSamples;
		int16*					m_pData;
	};

	// Instrument
	class LInstrument
	{
	public:
		LInstrument();
		~LInstrument();

		void					Prepare();
		void					AllocateSamples(int n);
		void					DestroySamples();

		LSample&				GetSampleRef(int i)											{ return m_pSamples[i]; }
		const LSample&			GetSampleRef(int i)									const	{ return m_pSamples[i]; }
		const LSample*			GetSamplePtr(int i)									const	{ return &m_pSamples[i]; }
		const LSample*			GetSampleForNote(int Note)							const	{ return &m_pSamples[m_SampleTable[Note]]; }
		int						GetSampleIndexForNote(int Note)						const	{ return m_SampleTable[Note]; }
		int						GetNumSamples()										const	{ return m_nSamples; }
		bool					IsValidSample(int i)								const	{ return i >= 0 && i < m_nSamples; }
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
		uint8					m_nSamples;
		LSample*				m_pSamples;
	};

	friend class				FMODTrack;

public:
	FMODSong();
	~FMODSong();

	void						CleanUp();
	bool						Load(FInputStream&, FMODInfo * = nullptr);		// Loads any supported format

	bool						IsReady()											const	{ return m_bReady; }
	bool						HasFormatFlag(int f)								const	{ return (m_FormatFlags & f) != 0; }
	int							GetNumTracks()										const	{ return m_nTracks; }
	int							GetNumOrders()										const	{ return m_nOrders; }
	int							GetInitialBPM()										const	{ return m_InitialBPM; }
	int							GetInitialSpeed()									const	{ return m_InitialSpeed; }
	int							GetEmulation()										const	{ return m_Emulation; }
	const LInstrument&			GetInstrumentRef(int i)								const	{ return m_pInstruments[i]; }

private:
	void						Prepare();
	bool						IsValidNote(int iInst, int Note)					const;
	bool						IsValidInstrument(int iInst)						const;

	void						AllocatePatterns(int n);
	void						AllocateInstruments(int n);

	bool						LoadMOD(FInputStream&, FMODInfo * = nullptr);	// Loads a .mod module
	bool						LoadMTM(FInputStream&, FMODInfo * = nullptr);	// Loads a .mtm module
	bool						LoadS3M(FInputStream&, FMODInfo * = nullptr);	// Loads a .s3m module
	bool						LoadXM (FInputStream&, FMODInfo * = nullptr);	// Loads a .xm module

private:
	bool						m_bReady;									// If loaded
	uint16						m_FormatFlags;								// Format specific flags
	uint8						m_Emulation;								// Tracker emulation
	uint8						m_InitialSpeed;								// Initial Speed
	uint8						m_InitialBPM;								// Initial BPM
	uint8						m_InitialGlobalVolume;						// 0 - 64
	uint8						m_InitialPan[MOD_MAX_TRACKS];				// Pan settings for all tracks
	uint8						m_PatternOrders[MOD_MAX_ORDERS];			// Pattern orders
	uint8						m_nTracks;									// Number of tracks/channels
	uint8						m_nInstruments;								// Number of instruments
	uint16						m_nOrders;									// Number of pattern orders (song length)
	uint16						m_nPatterns;								// Number of patterns
	uint16						m_iRestartPosition;							// Restart position when looping

	LPattern*					m_pPatterns;
	LInstrument*				m_pInstruments;
};
