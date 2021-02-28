// ----------------------------------------------------------------
// File: mod_voice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/atomic.h>

class FModuleWaveform;
struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FModuleVoice
// Description: N/A
// ----------------------------------------------------------------
class FModuleVoice
{
public:
	// Resample interpolation
	enum class FInterpolation : uint32
	{
		NONE,
		CUBIC
	};

	// Start voice at the specified offset
	bool Start(uint SampleOffset);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();

	// Set volume
	void SetMute(bool bMute) { m_bMute = bMute; }
	// Set volume
	void SetVolume(fp32 Left, fp32 Right) { m_aVolume[0] = Left; m_aVolume[1] = Right; }
	// Set sample rate
	void SetSampleRate(uint SampleRate) { m_SampleRate = SampleRate; }
	// Set waveform and looping parameters
	void SetWaveform(const FModuleWaveform*);
	// Set resample interpolation
	void SetInterpolation(FInterpolation Interpolation) { m_Interpolation = Interpolation; }
	// Copy RMS from other voice
	void CopyRMS(const FModuleVoice& Source) { m_MeanSquareEnvelope = Source.m_MeanSquareEnvelope; }

	// Returns true if currently playing
	bool IsPlaying() const;
	// Returns RMS without any volume applied
	fp32 GetRMS() const { return FMath::Sqrt(m_MeanSquareEnvelope); }
	// Returns the current channel volume
	fp32 GetVolume(int iChannel) const { return m_aCurrentVolume[iChannel]; }

	// Reset
	void Reset(const FAudioMixInfo&);
	// Mix audio
	void Mix(const FAudioMixInfo&, fp32 OuterVolume);

private:
	FModuleWaveform const* m_pWaveform = nullptr;
	sint64 m_Position = 0;
	sint64 m_ResumePosition = 0;
	sint64 m_WaveformEnd = 0;
	sint64 m_LoopStart = 0;
	sint64 m_LoopEnd = 0;
	uint32 m_SampleRate = 0;
	sint32 m_Speed = 0;
	fp32 m_aVolume[2] = { 0.0f, 0.0f };
	fp32 m_aCurrentVolume[2] = { 0.0f, 0.0f };
	fp32 m_MeanSquareEnvelope = 0.0f;
	uint8 m_Flags = 0;
	uint8 m_ResumeFlags = 0;
	bool m_bMute = false;

	// Only these atomic variable can be set from main thread at any time
	atomic<FInterpolation> m_Interpolation = FInterpolation::CUBIC; 
};
