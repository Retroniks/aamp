// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_LOG
#define FRAMEWORK_LOG

#include "base.h"
#include "shared_ptr.h"

namespace NFramework
{
	class CString;

	// Log
	class CLog
	{
	public:
		class ILogger
		{
		public:
			virtual ~ILogger() { }
			virtual void Write(const char *) pure;
		};

		static void Attach(const TSharedPtr<ILogger> &);
		static void Detach(const TSharedPtr<ILogger> &);
		static void Write(const CString &);
		static void Write(const char *, ...);
	};

}

#endif
