// ----------------------------------------------------------------
// File: audioconstants.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Maximum number of supported output channels (7.1 surround)
inline constexpr int F_AUDIO_MAX_CHANNELS = 8;

// ----------------------------------------------------------------
// Enum:		FAudioChannel
// Description:	Speaker channel indices for standard 7.1 surround
//				layout. Matches the ordering used by
//				WAVEFORMATEXTENSIBLE and most platform audio APIs.
// ----------------------------------------------------------------
enum FAudioChannel
{
	F_AUDIO_CHANNEL_L	= 0,	// Front left
	F_AUDIO_CHANNEL_R	= 1,	// Front right
	F_AUDIO_CHANNEL_C	= 2,	// Center
	F_AUDIO_CHANNEL_LFE	= 3,	// Low-frequency effects (subwoofer)
	F_AUDIO_CHANNEL_RL	= 4,	// Rear left
	F_AUDIO_CHANNEL_RR	= 5,	// Rear right
	F_AUDIO_CHANNEL_SL	= 6,	// Side left
	F_AUDIO_CHANNEL_SR	= 7,	// Side right
};
