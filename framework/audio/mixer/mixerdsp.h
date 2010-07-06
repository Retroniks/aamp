// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mixerdsp.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MIXERDSP
#define FRAMEWORK_MIXERDSP

#include <framework/base/base.h>

class FAudioDevice;

class FMixerDSPContext
{
public:
};

class FMixerDSP
{
public:
	// Old:
	FMixerDSP(FAudioDevice* pAudioDevice) { }
	virtual ~FMixerDSP() { }
	virtual void Reset() pure;
	virtual void Process(int32 Input, int32& rOutput) pure;
	virtual void Process(int32 InputL, int32 InputR, int32& rOutputL, int32& rOutputR) pure;
	virtual bool IsDone(int Position, int Length) pure;

	// New interface goes here:
	//virtual void Process(FMixerDSPContext *, int32 *pSamples, int32 nSamples) pure;
};

#endif
