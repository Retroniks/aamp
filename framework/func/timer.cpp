// ----------------------------------------------------------------
// File: timer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/sys.h>
#include "timer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTimer::CTimer()
{
	m_EndTime = m_StartTime = NFoo::GetTickCount();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTimer::~CTimer()
{
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CTimer::Reset()
{
	m_StartTime = m_EndTime;
}

// ----------------------------------------------------------------
// Name:		ElapsedSeconds_fp32
// Description: None
// ----------------------------------------------------------------
fp32 CTimer::ElapsedSeconds_fp32()
{
	m_EndTime = NFoo::GetTickCount();

	return fp32(m_EndTime - m_StartTime) / fp32(NFoo::GetTickFrequency());
}

// ----------------------------------------------------------------
// Name:		ElapsedSeconds_fp64
// Description: None
// ----------------------------------------------------------------
fp64 CTimer::ElapsedSeconds_fp64()
{
	m_EndTime = NFoo::GetTickCount();

	return fp64(m_EndTime - m_StartTime) / fp64(NFoo::GetTickFrequency());
}
