// ----------------------------------------------------------------
// File: dsp_foldbackdistortion.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/mixer/mixerdsp.h>

//
// Simple Distortion
//
class CFoldBackDistortion : public FMixerDSP
{
public:
	CFoldBackDistortion(FAudioDriver*, int Threshold);

	void	Reset() { }
	void	Process(int32 Input, int32& rOutput);
	void	Process(int32 InputL, int32 InputR, int32& rOutputL, int32& rOutputR);
	bool	IsDone(int Position, int Length) { return true; }

private:
	int32	m_Threshold;
};
