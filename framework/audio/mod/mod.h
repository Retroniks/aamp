// ----------------------------------------------------------------
// File: mod.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/container/string.h>
#include <framework/base/container/staticstring.h>
#include "mod_instrument.h"
#include "mod_constants.h"
#include "mod_pattern.h"

class FReader;

// ----------------------------------------------------------------
// Class:		FModuleInfo
// Description: Optional module information
// ----------------------------------------------------------------
struct FModuleInfo
{
	FString m_Name;
	FString m_Comment;
	FString m_TrackerName;
	FArray<FString> m_InstrumentNames;
	FStaticString m_Format;
};

// ----------------------------------------------------------------
// Class:		FModulePreferences
// Description: N/A
// ----------------------------------------------------------------
struct FModulePreferences
{
	FModulePreferences() : m_bNTSC(false), m_StereoSeparation(50) { }

	bool m_bNTSC;			// MOD only: Use NTSC clock rate as opposed to PAL
	int m_StereoSeparation; // MOD only: 0 - 100
};

// ----------------------------------------------------------------
// Class:		FModuleSong
// Description: Mod container object
// ----------------------------------------------------------------
class FModuleSong : public FClass
{
	F_CLASS_DECLARE(FModuleSong, FClass);

public:
	enum LTracker
	{
		TRACKER_PT,		// ProTracker
		TRACKER_ST3,	// ScreamTracker 3
		TRACKER_FT2		// FastTracker 2
	};

	FModuleSong();
	~FModuleSong();

	// Loads any supported module
	bool Load(FReader&, const FModulePreferences&, FModuleInfo * = nullptr);
	// Returns true if loaded
	bool IsLoaded() const { return m_bLoaded; }
	// Returns true if this song is emulating the specified tracker
	bool IsTracker(LTracker Tracker) const { return m_Tracker == Tracker; }
	// Returns true if this song have the specified format specific flag
	bool HasFormatFlag(int f) const { return (m_FormatFlags & f) != 0; }
	// Returns the initial tempo (BPM)
	int GetInitialTempo() const { return m_InitialTempo; }
	// Returns the initial speed
	int GetInitialSpeed() const { return m_InitialSpeed; }
	// Returns the initial panning for a channel
	int GetInitialPanning(int i) const { return m_aInitialPanning[i]; }
	// Returns the restart position if playback is looping
	int GetRestartPosition() const { return m_iRestartPosition; }
	// Returns the number of channels
	int GetNumChannels() const { return m_nChannels; }
	// Returns the number of patterns
	int GetNumPatterns() const { return m_Patterns.GetNum(); }
	// Returns the number of orders
	int GetNumOrders() const { return m_nOrders; }
	// Returns the number of instruments
	int GetNumInstruments() const { return m_Instruments.GetNum(); }
	// Returns a pattern order by index
	int GetOrder(int i) const { return m_aOrders[i]; }
	// Returns a pattern by index
	const FModulePattern& GetPattern(int i) const { return m_Patterns[i]; }
	// Returns a instrument by index
	const FModuleInstrument& GetInstrument(int i) const { return m_Instruments[i]; }

	// Returns true if the specified note is valid for the specified instrument
	bool IsValidNote(int iInstrument, int Note) const;
	// Returns true if the specified index is a valid pattern
	bool IsValidPattern(int iPattern) const { return m_Patterns.IsValidIndex(iPattern); }
	// Returns true if the specified index is a valid instrument
	bool IsValidInstrument(int iInstrument) const;
	// Returns true if the specified instrument and sample index is valid
	bool IsValidInstrumentSample(int iInstrument, int iSample) const;

private:
	// Clear memory
	void Clear();
	// Prepare song after properly loaded
	void Prepare();

	// Allocate n patterns
	void AllocatePatterns(int n);
	// Allocate n instruments
	void AllocateInstruments(int n);

	// Load .mod module
	bool LoadMOD(FReader&, const FModulePreferences&, FModuleInfo * = nullptr);
	// Load .mtm module
	bool LoadMTM(FReader&, const FModulePreferences&, FModuleInfo * = nullptr);
	// Load .s3m module
	bool LoadS3M(FReader&, const FModulePreferences&, FModuleInfo * = nullptr);
	// Load .xm module
	bool LoadXM(FReader&, const FModulePreferences&, FModuleInfo * = nullptr);

private:
	FArray<FModulePattern> m_Patterns;				// Pattern list
	FArray<FModuleInstrument> m_Instruments;		// Instrument list

	LTracker m_Tracker;								// Tracker emulation
	uint16 m_nOrders;								// Number of pattern orders (song length)
	uint16 m_FormatFlags;							// Format specific flags
	uint16 m_iRestartPosition;						// Restart position when looping
	uint8 m_nChannels;								// Number of channels
	uint8 m_InitialSpeed;							// Initial speed
	uint8 m_InitialTempo;							// Initial tempo (BPM)
	uint8 m_InitialGlobalVolume;					// 0 - 64
	uint8 m_aInitialPanning[F_MOD_MAX_CHANNELS];	// Panning for all channels
	uint8 m_aOrders[F_MOD_MAX_ORDERS];				// Pattern orders
	bool m_bLoaded;									// If loaded
};

#define F_MOD_HANDLE_IO(p)							{ if (!(p)) { FLog::Error("Read error"); return false; } }
