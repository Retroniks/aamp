// ----------------------------------------------------------------
// File: dsp_chorus.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/mixer/mixer.h>

/*
// ----------------------------------------------------------------
// Class:		FMixerDSP_Chorus
// Description: N/A
// ----------------------------------------------------------------
class FMixerDSP_Chorus : public FMixerDSP
{
public:
	FMixerDSP_Chorus(FAudioDriver*, int Delay = 30, int Depth = 5, int Rate = 5000);  // In milliseconds
	~FMixerDSP_Chorus();

	void	Reset();
	void	Process(int32 Input, int32& rOutput);
	void	Process(int32 InputL, int32 InputR, int32& rOutputL, int32& rOutputR);
	bool	IsDone(int Position, int Length) { return true; }

private:
	// Sweep
	int32	m_BufferDepth;

	uint8*	m_pSinTable;
	int32	m_SinTableIndex;
	int32	m_SinTableLength;
	int32	m_SinStereoSeparation;

	// Buffers
	int32	m_BufferIndex;
	int32	m_BufferSize;
	int32*	m_pBuffers[2];
};
*/
