// ----------------------------------------------------------------
// File: tracelog.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/smartptr.h>

class FString;

// ----------------------------------------------------------------
// Class:		FTraceLog
// Description: For logging trace output
// ----------------------------------------------------------------
class FTraceLog
{
public:
	class FTraceCallback
	{
	public:
		virtual ~FTraceCallback() { }
		virtual void OnTrace(const char*) pure;
	};

	static void Attach(const FSharedPtr<FTraceCallback>&);
	static void Detach(const FSharedPtr<FTraceCallback>&);
	static void DetachAll();
	static void OnTrace(const char*);
};
