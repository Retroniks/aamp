// ----------------------------------------------------------------
// File: nocopy.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_NOCOPY
#define FRAMEWORK_NOCOPY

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
