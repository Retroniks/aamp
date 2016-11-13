// ----------------------------------------------------------------
// File: voice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FWaveform;
class FSubmixVoice;

// ----------------------------------------------------------------
// Class:		FVoice
// Description: N/A
// ----------------------------------------------------------------
class FVoice
{
	F_DISALLOW_COPY_AND_ASSIGN(FVoice);

public:
	FVoice(FSubmixVoice& rSend);
	~FVoice();

	// Start voice at the specified offset
	bool Start(uint SampleOffset);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();

	// Set volume
	void SetVolume(fp32 Left, fp32 Right) { m_aVolume[0] = Left; m_aVolume[1] = Right; }
	// Set sample rate
	void SetSampleRate(uint SampleRate) { m_SampleRate = SampleRate; }
	// Set waveform and looping parameters
	void SetWaveform(const FWaveform*);
	// Copy RMS from other voice
	void CopyRMS(const FVoice& Source) { m_MeanSquareEnvelope = Source.m_MeanSquareEnvelope; }

	// Returns true if currently playing
	bool IsPlaying() const;
	// Returns RMS without any volume applied
	fp32 GetRMS() const { return FMath::Sqrt(m_MeanSquareEnvelope); }
	// Returns the current channel volume
	fp32 GetVolume(int iChannel) const { return m_aCurrentVolume[iChannel]; }

	// Mix audio
	void Mix(const struct FMixerContext&);

private:
	FSubmixVoice* m_pSend;
	FWaveform const* m_pWaveform;
	sint64 m_Position;
	sint64 m_ResumePosition;
	sint32 m_Speed;
	sint64 m_WaveformEnd;
	sint64 m_LoopStart;
	sint64 m_LoopEnd;
	uint32 m_SampleRate;
	fp32 m_aVolume[2];
	fp32 m_aCurrentVolume[2];
	fp32 m_MeanSquareEnvelope;
	uint8 m_Flags;
	uint8 m_ResumeFlags;
};
