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
	void SetVolume(fp32 Left, fp32 Right) { m_VolumeL = Left; m_VolumeR = Right; }
	// Set sample rate
	void SetSampleRate(uint SampleRate) { m_SampleRate = SampleRate; }
	// Set waveform and looping parameters
	void SetWaveform(const FWaveform*);
	// Copy envelope from other voice
	void CopyEnvelope(const FVoice& Source) { m_Envelope = Source.m_Envelope; }

	// Returns true if currently playing
	bool IsPlaying() const;
	// Returns waveform level output for left channel
	fp32 GetEnvelopeL() const { return m_Envelope * m_CurrentVolumeL; }
	// Returns waveform level output for right channel
	fp32 GetEnvelopeR() const { return m_Envelope * m_CurrentVolumeR; }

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
	fp32 m_VolumeL;
	fp32 m_VolumeR;
	fp32 m_CurrentVolumeL;
	fp32 m_CurrentVolumeR;
	fp32 m_Envelope;
	uint8 m_Flags;
	uint8 m_ResumeFlags;
};
