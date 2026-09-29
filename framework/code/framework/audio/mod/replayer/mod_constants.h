// ----------------------------------------------------------------
// File: mod_constants.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// Global mod related constants
enum
{
	// Limits
	F_MOD_MAX_CHANNELS			= 64,
	F_MOD_MAX_VIRTUAL_CHANNELS	= 256,
	F_MOD_MAX_ORDERS			= 256,
	F_MOD_MAX_PATTERNS			= 256,
	F_MOD_MAX_NOTES				= 120,		// 10 octaves
	F_MOD_MAX_ENVELOPE_POINTS	= 25,

	// Special notes
	F_MOD_NOTE_KEY_OFF			= 0x7F,
	F_MOD_NOTE_CUT				= 0x7E,
	F_MOD_NOTE_FADE				= 0x7D,

	// Mixer changes
	F_MOD_MIXERCHANGE_PERIOD	= F_BIT(0),
	F_MOD_MIXERCHANGE_VOLUME	= F_BIT(1),
	F_MOD_MIXERCHANGE_RESONANT_FILTER	= F_BIT(2),
	F_MOD_MIXERCHANGE_RETRIG	= F_BIT(3),
	F_MOD_MIXERCHANGE_STOP		= F_BIT(4),
	F_MOD_MIXERCHANGE_RESUME	= F_BIT(5),
	F_MOD_MIXERCHANGE_RELEASE_SUSTAIN_LOOP	= F_BIT(6),
	F_MOD_MIXERCHANGE_SAMPLE = F_BIT(7),		// The instrument or sample of a playing voice changed without a restart
};

// Loop mode
enum class FModuleLoopMode
{
	AUTO,
	NEVER,
	ALWAYS
};
