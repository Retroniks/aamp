// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: tracelog.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_TRACELOG
#define FRAMEWORK_TRACELOG

#include "base.h"
#include "shared_ptr.h"

namespace NFramework
{
	class CString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTraceLog
	// Description: For logging trace output
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTraceLog
	{
	public:
		class CTraceCallback
		{
		public:
			virtual ~CTraceCallback() { }
			virtual void OnTrace(const char *) pure;
		};

		static void Attach(const TSharedPtr<CTraceCallback> &);
		static void Detach(const TSharedPtr<CTraceCallback> &);
		static void DetachAll();
		static void OnTrace(const char *);
	};
}

#endif
