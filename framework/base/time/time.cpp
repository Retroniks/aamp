// ----------------------------------------------------------------
// File: time.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "time.h"

FTime FTime::ms_Origin = FTime::FromSeconds(-F_FP32_PMAX);

// ----------------------------------------------------------------
// Function:	Snapshot
// Description: N/A
// ----------------------------------------------------------------
void FTimestamp::Snapshot()
{
	m_Time = FSystem::GetTime();
}

// ----------------------------------------------------------------
// Function:	GetTimeSince
// Description: N/A
// ----------------------------------------------------------------
FTime FTimestamp::GetTimeSince() const
{
	return FSystem::GetTime() - m_Time;
}
