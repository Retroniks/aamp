// ----------------------------------------------------------------
// File: common.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

#define AAMP_VERSION "v2.2.0"
#define AAMP_AUTHOR "Marcus Buretorp (marcus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

// Constants
inline constexpr auto AAMP_HEADROOM_MODULE_DB = -10.0f;
inline constexpr auto AAMP_HEADROOM_DECODER_DB = 0.0f;
inline constexpr auto AAMP_LIMITER_THRESHOLD = -0.3f;
inline constexpr auto AAMP_LIMITER_RELEASE_TIME = 0.5f;

const FPath& AGetUserProfileDirectory();
