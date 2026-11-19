// ----------------------------------------------------------------
// File: common.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

#define A_VERSION "v3.0.0"
#define A_AUTHOR "Marcus Buretorp (marcus.buretorp@gmail.com)"

// Constants
inline constexpr auto A_HEADROOM_MODULE_DB = -8.0f;
inline constexpr auto A_HEADROOM_DECODER_DB = 0.0f;
inline constexpr auto A_LIMITER_THRESHOLD = -0.3f;
inline constexpr auto A_LIMITER_RELEASE_TIME = 0.5f;
inline constexpr const char* A_SUPPORTED_FILE_TYPES[] = {
	"mod",
	"mtm",
	"s3m",
	"it",
	"xm",
	"psm",
	"stm",
	"669",
	"ptm",
	"mdl",
	"ult",
	"dmf",
	"wav",
	"mp3",
	"flac"
};
