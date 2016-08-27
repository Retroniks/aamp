// ----------------------------------------------------------------
// File: mod_constants.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// Global mod related constants
enum
{
	// Limits
	F_MOD_MAX_CHANNELS			= 64,
	F_MOD_MAX_ORDERS			= 256,
	F_MOD_MAX_PATTERNS			= 256,
	F_MOD_MAX_NOTES				= 96,		// 8 octaves

	// Special notes
	F_MOD_NOTE_KEY_OFF			= 0x7F,

	// Mixer changes
	F_MOD_MIXERCHANGE_PERIOD	= F_BIT(0),
	F_MOD_MIXERCHANGE_VOLUME	= F_BIT(1),
	F_MOD_MIXERCHANGE_PANNING	= F_BIT(2),
	F_MOD_MIXERCHANGE_RETRIG	= F_BIT(3),
	F_MOD_MIXERCHANGE_STOP		= F_BIT(4),
	F_MOD_MIXERCHANGE_RESUME	= F_BIT(5),

	// Player flags
	F_MOD_FLOWFLAG_LOOP			= F_BIT(0),	// Rewind the song to the restart position when reached the end
	F_MOD_FLOWFLAG_NOJUMPBACK	= F_BIT(1), // Don't allow song to jump back in the pattern orders table
};
