// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_LOG_
#define _FRAMEWORK_LOG_

#include <foo/base/base.h>

namespace NFramework
{
	class CString;

	//
	// Log
	//
	class CLog
	{
	public:
		//
		// Logger
		//
		class CLogger
		{
		public:
			virtual void Write(const int8 *) pure;
		};


		static void Attach(CLogger *);
		static void Detach(CLogger *);
		static void SetVerboseThreshold(uint8 _Threshold);
		static void Write(const char *, ...);
		static void Write(int _VerboseLevel, const char *, ...);
		
	private:
		static uint8 ms_VerboseThreshold;
	};

}

#endif
