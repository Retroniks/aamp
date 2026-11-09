// ----------------------------------------------------------------
// File: pixeleffect.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec4.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/renderer/canvas.h>

class FGpuContext;
class FGpuFramebuffer;
class FGpuGeometry;
class FGpuTexture;
class FRenderContext;
class FStepInfo;
class FMixerDSP_SpectrumAnalyzer;

// Effect modes, the values index the mode table
enum class APixelMode
{
	FIRE,
	WATERFALL
};

// ----------------------------------------------------------------
// Class:		APixelEffect
// Description:	Old school pixel effects that run on the GPU
// ----------------------------------------------------------------
class APixelEffect
{
	F_DELETE_COPY_MOVE_ASSIGN(APixelEffect);

	// Most magnitudes the step shader takes
	static constexpr int MAX_MAGNITUDES = 128;

	struct LStepConstants
	{
		ivec4 m_Grid;							// width, height, number of magnitudes, random seed
		vec4 m_Params;							// decay, feed gain, spark energy, cell size
		vec4 m_Levels;							// channel pitch, left bar x, right bar x, bar width
		vec4 m_aMagnitudes[MAX_MAGNITUDES / 4];	// Input magnitudes
	};

public:
	// Number of modes
	static constexpr int NUM_MODES = 2;

	APixelEffect();
	~APixelEffect();

	// Sizes the grid and plans steps, clears on mode change
	void Update(const FStepInfo& StepInfo, const ivec2& AreaSize, float32 DisplayScale, APixelMode Mode);
	// Feeds the feed rows from the spectrum bars
	void FeedSpectrum(const FMixerDSP_SpectrumAnalyzer& Analyzer);
	// Feeds the feed rows from interleaved channel levels
	void FeedLevels(const float32* pLevels, int nChannels, int ChannelPitch, int LeftBarX, int RightBarX, int BarWidth);
	// Stops feeding so the energy dies down
	void StopFeed();
	// Sets the final UI hue shift in degrees to compensate when generating palettes
	void SetHue(int Hue) { m_Hue = Hue % 360; }
	// Creates the targets and records the pending steps
	void Render(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad);
	// Paints the current target scaled up into the area
	void Paint(FCanvas* pCanvas, const FCanvasRect& AreaRect) const;
	// Frees the targets and the palettes
	void Release();

	// Returns true while the targets are allocated
	bool IsAllocated() const { return m_aTargets[0] != nullptr; }

private:
	// Recreates the targets when the grid outgrows them
	void Resize(FGpuContext* pContext);
	// Creates the mode palette on first use and binds it
	void BindPalette(FGpuContext* pContext);

private:
	FUniquePtr<FGpuFramebuffer> m_aTargets[2];
	FUniquePtr<FGpuTexture> m_aPaletteTextures[NUM_MODES];
	FGpuGraphicsAttrib m_aPaintAttribs[2];
	LStepConstants m_StepConstants = {};
	ivec2 m_Size = ivec2(0, 0);
	ivec2 m_TargetSize = ivec2(0, 0);
	APixelMode m_Mode = APixelMode::FIRE;
	float32 m_StepTime = 0.0f;
	uint32 m_StepSeed = 0;
	int m_PixelSize = 1;
	int m_nPendingSteps = 0;
	int m_iCurrent = 0;
	int m_iPaletteMode = -1;
	int m_Hue = 0;
	int m_PaletteHue = 0;
	bool m_bClearPending = false;
};
