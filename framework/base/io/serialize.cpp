// ----------------------------------------------------------------
// File: serialize.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "serialize.h"

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& s, const char* v)
{
	const uint32 Length = FStringTools::Length(v);

	s << Length;
	s.Write(v, Length);

	return s;
}
