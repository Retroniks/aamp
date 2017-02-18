// ----------------------------------------------------------------
// File: common.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>

#ifdef F_CPU_FEATURE_64BIT
#	define AAMP_ARCH "x86-64"
#else
#	define AAMP_ARCH "x86"
#endif

#define AAMP_VERSION "v2-alpha, " AAMP_ARCH
#define AAMP_AUTHOR "Markus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

const FPath& AGetUserProfileDirectory();
