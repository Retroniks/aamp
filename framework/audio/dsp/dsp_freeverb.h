// ----------------------------------------------------------------
// File: dsp_freeverb.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>
#include <framework/base/cpu/v128.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_Freeverb
// Description:	Schroeder reverb based on the Freeverb algorithm.
//				Uses 8 parallel comb filters fed into 4 series
//				allpass filters, processed with v128 SIMD (4 filters
//				per vector). Mono-in/stereo-out with stereo spread.
// ----------------------------------------------------------------
class alignas(16) FMixerDSP_Freeverb : public FMixerDSP
{
public:
	struct LParameters
	{
		float32 m_RoomSize;		// [0, 1]
		float32 m_Damping;		// [0, 1]
		float32 m_Wet;			// [0, 1]
		float32 m_Dry;			// [0, 1]
		float32 m_Width;		// [0, 1]
	};

	// Presets
	static const LParameters ms_PresetSmallRoom;
	static const LParameters ms_PresetMediumRoom;
	static const LParameters ms_PresetLargeHall;
	static const LParameters ms_PresetCathedral;
	static const LParameters ms_PresetPlate;

	FMixerDSP_Freeverb();
	~FMixerDSP_Freeverb();

	// Apply parameters
	void ApplyParameters(const LParameters& Parameters);
	// Returns current parameters
	const LParameters& GetParameters() const { return m_Parameters; }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	void AllocateBuffers();
	void FreeBuffers();
	void RecalculateCoefficients();
	void ClearBuffers();

	// Comb filter processing: 4 combs at a time via v128
	F_INLINE v128 ProcessCombGroup(int iChannel, int iGroup, float32 Input);
	// Allpass filter processing: 4 allpasses in series via scalar
	F_INLINE float32 ProcessAllpassChain(float32 Input, int iChannel);

private:
	// Comb filter tuning (Freeverb standard delay lengths at 44100 Hz)
	static constexpr int ms_nCombFilters = 8;
	static constexpr int ms_nAllpassFilters = 4;
	static constexpr int ms_StereoSpread = 23;

	// Base comb delay lengths (at 44100 Hz reference rate)
	static constexpr int ms_aCombDelays[ms_nCombFilters] = {
		1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617
	};

	// Base allpass delay lengths (at 44100 Hz reference rate)
	static constexpr int ms_aAllpassDelays[ms_nAllpassFilters] = {
		556, 441, 341, 225
	};

	// Comb filter state (2 groups of 4 for SIMD, 2 channels)
	struct alignas(16) LCombGroup
	{
		// Lowpass filter state
		float32 m_aFilterStore[4];
		// Delay line buffers
		float32* m_apBuffers[4];
		// Delay line lengths
		int m_aLengths[4];
		// Current write indices
		int m_aIndices[4];
	};

	// Allpass filter state (per channel)
	struct LAllpass
	{
		// Delay line buffer
		float32* m_pBuffer;
		// Delay line length
		int m_Length;
		// Current write index
		int m_Index;
	};

	// Comb feedback coefficient (RoomSize scaled)
	v128 m_CombFeedback;
	// Comb damping coefficient (Damping scaled)
	v128 m_CombDamp1;
	// Inverse damping coefficient (1 - Damp1)
	v128 m_CombDamp2;

	// 2 groups of 4 comb filters, 2 channels (L/R)
	LCombGroup m_aCombGroups[2][2];
	// 4 allpass filters, 2 channels (L/R)
	LAllpass m_aAllpasses[2][ms_nAllpassFilters];

	// Derived wet gain (main)
	float32 m_Wet1;
	// Derived wet gain (stereo crossfeed)
	float32 m_Wet2;

	// Current sample rate
	uint32 m_SampleRate;

	// Parameters
	LParameters m_Parameters;
};
