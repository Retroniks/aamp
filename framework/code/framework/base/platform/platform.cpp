// ----------------------------------------------------------------
// File: platform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <ctime>
#include "platform.h"

// ----------------------------------------------------------------
// Function:	GetLocalTime
// Description:	N/A
// ----------------------------------------------------------------
int64 FPlatform::GetLocalTime()
{
	return (int64)time(nullptr);
}
