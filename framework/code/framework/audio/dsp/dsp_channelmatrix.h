// ----------------------------------------------------------------
// File: dsp_channelmatrix.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>
#include <framework/base/cpu/v128util.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_ChannelMatrix
// Description:	Applies a gain matrix to remap or mix channels
//				Each output channel is a weighted sum of all inputs
// ----------------------------------------------------------------
class FMixerDSP_ChannelMatrix : public FMixerDSP
{
	using LMatrix = float32[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS]; // [OutCh][InCh]

public:
	// Presets
	static const LMatrix ms_PresetIdentity;
	static const LMatrix ms_PresetStereoSwap;
	static const LMatrix ms_PresetStereoToMono;
	static const LMatrix ms_Preset51ToStereo;
	static const LMatrix ms_Preset71ToStereo;
	static const LMatrix ms_Preset71To51;

	FMixerDSP_ChannelMatrix(const LMatrix& Matrix);
	~FMixerDSP_ChannelMatrix() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Apply a new matrix (can be called at runtime)
	void ApplyMatrix(const LMatrix& Matrix);
	// Returns the current matrix
	const LMatrix& GetMatrix() const { return m_Matrix; }

private:
	// Gain matrix
	float32 m_Matrix[F_AUDIO_MAX_CHANNELS][F_AUDIO_MAX_CHANNELS];
	// Pre-transposed column-major 4x4 subblocks for SIMD processing
	v128 m_aBlocks[2][2][4];
	// Pre-computed duplicate rows for 2-channel SIMD path
	v128 m_aRow2[2];
};
