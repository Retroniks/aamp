// ----------------------------------------------------------------
// File: platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <chrono>
#include <ctime>
#include <thread>
#include "platform.h"

// ----------------------------------------------------------------
// Function:	ThreadYield
// Description:	N/A
// ----------------------------------------------------------------
void FPlatform::ThreadYield()
{
	std::this_thread::yield();
}

// ----------------------------------------------------------------
// Function:	GetMonotonicTime
// Description:	N/A
// ----------------------------------------------------------------
FTime FPlatform::GetMonotonicTime()
{
	// steady_clock rather than high_resolution_clock, which libstdc++ aliases to the settable system_clock
	const std::chrono::steady_clock::duration SinceEpoch = std::chrono::steady_clock::now().time_since_epoch();

	return FTime::FromNanosecondsI64(int64(std::chrono::duration_cast<std::chrono::nanoseconds>(SinceEpoch).count()));
}

// ----------------------------------------------------------------
// Function:	GetUnixTime
// Description:	N/A
// ----------------------------------------------------------------
int64 FPlatform::GetUnixTime()
{
	const time_t Now = time(nullptr);
	if (Now == time_t(-1))
		return 0;

	return int64(Now);
}
