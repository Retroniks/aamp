// ----------------------------------------------------------------
// File: mixereffect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MIXEREFFECT
#define FRAMEWORK_MIXEREFFECT

#include <foo/base/base.h>

namespace NFramework
{
	//
	// Mixer Effect
	//
	class IMixerEffect
	{
	public:
		virtual ~IMixerEffect() { }
		virtual void Reset() pure;
		virtual void Process(int32 Input, int32 &rOutput) pure;
		virtual void Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput) pure;
		virtual bool IsDone(int Position, int Length) pure;
	};
}

#endif
