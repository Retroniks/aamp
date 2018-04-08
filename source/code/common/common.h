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

#define AAMP_VERSION "v2.0.0-alpha " AAMP_ARCH
#define AAMP_AUTHOR "Marcus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

const FPath& AGetUserProfileDirectory();
