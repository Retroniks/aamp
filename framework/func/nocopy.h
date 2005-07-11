// ----------------------------------------------------------------
// File: nocopy.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_NOCOPY_
#define _FRAMEWORK_NOCOPY_

//
namespace NFramework
{

	//
	class CNonCopyable
	{
	public:
		CNonCopyable() { } // gcc whine

	private:
		CNonCopyable(const CNonCopyable &) { }
		void operator =(const CNonCopyable &) { }
	};

}

#endif
