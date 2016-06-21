// ----------------------------------------------------------------
// File: mod_constants.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

enum
{
	// Limits
	MOD_MAX_CHANNELS			= 32,
	MOD_MAX_ORDERS				= 256,
	MOD_MAX_PATTERNS			= 256,
	MOD_MAX_INSTRUMENTS			= 128,
	MOD_MAX_SAMPLES				= 16,

	// Tracker emulation
	MOD_EMULATION_PT			= 0,		// ProTracker
	MOD_EMULATION_ST3			= 1,		// ScreamTracker 3
	MOD_EMULATION_FT2			= 2,		// FastTracker 2

	// Instrument envelopes
	MOD_ENVELOPE_ON				= F_BIT(0),
	MOD_ENVELOPE_SUSTAIN		= F_BIT(1),
	MOD_ENVELOPE_LOOP			= F_BIT(2),

	// Misc
	MOD_NOTE_KEYOFF				= 0x7F,
	MOD_PLAYMODE_ONE_SHOT		= 0,
	MOD_PLAYMODE_LOOP_FORWARD	= 1,
	MOD_PLAYMODE_LOOP_PINGPONG	= 2,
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
