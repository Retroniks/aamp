// ----------------------------------------------------------------
// File: nocopy.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_NOCOPY
#define FRAMEWORK_NOCOPY

namespace NFramework
{
	class CNoCopy
	{
	public:
		CNoCopy() { } // gcc whine

	private:
		CNoCopy(const CNoCopy &) { }
		void operator = (const CNoCopy &) { }
	};
}

#endif
