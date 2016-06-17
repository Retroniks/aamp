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

class FInputStream;

// ----------------------------------------------------------------
// Class:		FModuleInfo
// Description: Optional Module Information
// ----------------------------------------------------------------
struct FModuleInfo
{
	FString m_Name;
	FString m_Comment;
	FString m_TrackerName;
	FStaticString m_Format;
};

// ----------------------------------------------------------------
// Class:		FModuleSong
// Description: Mod container object
// ----------------------------------------------------------------
class FModuleSong : public FClass
{
	friend class FModuleReplayer;

	F_CLASS_DECLARE(FModuleSong, FClass);

public:
	friend class				FModuleChannel;

public:
	FModuleSong();
	~FModuleSong();

	void						CleanUp();
	bool						Load(FInputStream&, FModuleInfo * = nullptr);		// Loads any supported format

	bool						IsReady()											const	{ return m_bReady; }
	bool						HasFormatFlag(int f)								const	{ return (m_FormatFlags & f) != 0; }
	int							GetNumChannels()									const	{ return m_nChannels; }
	int							GetNumOrders()										const	{ return m_nOrders; }
	int							GetInitialBPM()										const	{ return m_InitialBPM; }
	int							GetInitialSpeed()									const	{ return m_InitialSpeed; }
	int							GetEmulation()										const	{ return m_Emulation; }
	const FModuleInstrument&	GetInstrumentRef(int i)								const	{ return m_Instruments[i]; }

private:
	void						Prepare();
	bool						IsValidNote(int iInst, int Note)					const;
	bool						IsValidInstrument(int iInst)						const;

	void						AllocatePatterns(int n);
	void						AllocateInstruments(int n);

	bool						LoadMOD(FInputStream&, FModuleInfo * = nullptr);	// Loads a .mod module
	bool						LoadMTM(FInputStream&, FModuleInfo * = nullptr);	// Loads a .mtm module
	bool						LoadS3M(FInputStream&, FModuleInfo * = nullptr);	// Loads a .s3m module
	bool						LoadXM (FInputStream&, FModuleInfo * = nullptr);	// Loads a .xm module

private:
	bool m_bReady;									// If loaded
	uint16 m_FormatFlags;							// Format specific flags
	uint8 m_Emulation;								// Tracker emulation
	uint8 m_InitialSpeed;							// Initial Speed
	uint8 m_InitialBPM;								// Initial BPM
	uint8 m_InitialGlobalVolume;					// 0 - 64
	uint8 m_InitialPanning[MOD_MAX_CHANNELS];		// Panning for all channels
	uint8 m_PatternOrders[MOD_MAX_ORDERS];			// Pattern orders
	uint8 m_nChannels;								// Number of channels
	uint16 m_nOrders;								// Number of pattern orders (song length)
	uint16 m_iRestartPosition;						// Restart position when looping

	FArray<FModulePattern> m_Patterns;
	FArray<FModuleInstrument> m_Instruments;
};
