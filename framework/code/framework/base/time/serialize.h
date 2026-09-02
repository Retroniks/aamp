// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/serialize.h>
#include "date.h"
#include "time.h"
#include "timeofday.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FDuration serialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FDuration& Duration)
{
	return s >> Duration.m_Nanoseconds;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FDuration serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FDuration& Duration)
{
	return s << Duration.m_Nanoseconds;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FTime serialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FTime& Time)
{
	return s >> Time.m_Nanoseconds;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FTime serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FTime& Time)
{
	return s << Time.m_Nanoseconds;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FTimeOfDay serialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FTimeOfDay& TimeOfDay)
{
	return s >> TimeOfDay.m_Milliseconds;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FTimeOfDay serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FTimeOfDay& TimeOfDay)
{
	return s << TimeOfDay.m_Milliseconds;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FDate serialization
// ----------------------------------------------------------------
F_INLINE FReader& operator >> (FReader& s, FDate& Date)
{
	return s >> Date.m_Date;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FDate serialization
// ----------------------------------------------------------------
F_INLINE FWriter& operator << (FWriter& s, const FDate& Date)
{
	return s << Date.m_Date;
}
