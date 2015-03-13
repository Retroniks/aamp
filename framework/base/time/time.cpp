// ----------------------------------------------------------------
// File: time.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "time.h"

FTime FTime::ms_Origin(-F_FP32_PMAX);

// ----------------------------------------------------------------
// Function:	Snapshot
// Description: N/A
// ----------------------------------------------------------------
void FTimestamp::Snapshot()
{
	m_Time = FSystem::GetTime();
}

// ----------------------------------------------------------------
// Function:	operator FTime
// Description: N/A
// ----------------------------------------------------------------
FTimestamp::operator FTime () const
{
	return FSystem::GetTime() - m_Time;
}
