// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_LOG
#define FRAMEWORK_LOG

#include "base.h"

namespace NFramework
{
	class CString;

	// Log
	class CLog
	{
	public:
		class CLogger
		{
		public:
			virtual void Write(const char *) pure;
		};

		static void Attach(CLogger *);
		static void Detach(CLogger *);
		static void Write(const CString &);
		static void Write(const char *, ...);
	};

}

#endif
