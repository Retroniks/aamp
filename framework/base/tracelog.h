// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: tracelog.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_TRACELOG
#define FRAMEWORK_TRACELOG

#include "base.h"
#include "smartptr.h"

class FString;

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

	static void Attach(const FSharedPtr<CTraceCallback> &);
	static void Detach(const FSharedPtr<CTraceCallback> &);
	static void DetachAll();
	static void OnTrace(const char *);
};

#endif
