// ----------------------------------------------------------------
// File: common.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

#ifdef F_CPU_FEATURE_64BIT
#	define AAMP_ARCH "64-bit"
#else
#	define AAMP_ARCH "32-bit"
#endif

#define AAMP_VERSION "v2.1.1 " AAMP_ARCH
#define AAMP_AUTHOR "Marcus Buretorp (marcus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

// Constants
inline constexpr auto AAMP_HEADROOM_MODULE_DB = -10.0f;
inline constexpr auto AAMP_HEADROOM_DECODER_DB = 0.0f;
inline constexpr auto AAMP_LIMITER_THRESHOLD = -0.3f;
inline constexpr auto AAMP_LIMITER_RELEASE_TIME = 0.25f;

const FPath& AGetUserProfileDirectory();
