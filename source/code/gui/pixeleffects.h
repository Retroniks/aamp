// ----------------------------------------------------------------
// File: pixeleffects.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/arrayview.h>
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

// ----------------------------------------------------------------
// Class:		APixelEffects
// Description:	Old school pixel effects that run on the GPU
// ----------------------------------------------------------------
class APixelEffects
{
	F_DELETE_COPY_MOVE_ASSIGN(APixelEffects);

public:
	// Number of modes
	static constexpr int NUM_MODES = 2;
	// Most magnitudes the step shader takes
	static constexpr int MAX_MAGNITUDES = 128;

	// Shader constants
	struct LStepConstants
	{
		ivec4 m_Grid;							// width, height, number of magnitudes, random seed
		vec4 m_Params;							// decay, feed gain, spark energy, cell size
		vec4 m_Levels;							// channel pitch, left bar x, right bar x, bar width
		vec4 m_aMagnitudes[MAX_MAGNITUDES / 4];	// Input magnitudes
	};

	// Effect modes
	enum class LMode
	{
		FIRE,
		WATERFALL
	};

public:
	APixelEffects();
	~APixelEffects();

	// Updates grid size, mode and pending steps
	void Update(const FStepInfo& StepInfo, const ivec2& ContentSize, int DisplayScale, LMode Mode);
	// Feeds the effect from spectrum bar magnitudes
	void FeedSpectrum(FArrayView<const float32> Magnitudes);
	// Feeds the effect from interleaved left and right channel levels
	void FeedLevels(FArrayView<const float32> Levels, int ChannelPitch, int LeftBarX, int RightBarX, int BarWidth);
	// Stops feeding so the energy dies down
	void StopFeed();
	// Sets the final UI hue shift in degrees to compensate when generating palettes
	void SetHue(int Hue) { m_Hue = Hue % 360; }
	// Creates targets and records the pending steps
	void Render(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad);
	// Paints current target scaled up into the content
	void Paint(FCanvas* pCanvas, const FCanvasRect& ContentRect) const;
	// Frees targets and palettes
	void Release();

	// Returns true while the targets are allocated
	bool IsAllocated() const { return m_aTargets[0] != nullptr; }

private:
	// Recreates targets when the grid outgrows them
	void Resize(FGpuContext* pContext);
	// Binds palette of the mode
	void BindPalette(FGpuContext* pContext);

private:
	FUniquePtr<FGpuFramebuffer> m_aTargets[2];
	FUniquePtr<FGpuTexture> m_aPaletteTextures[NUM_MODES];
	FGpuGraphicsAttrib m_PaintAttrib;
	LStepConstants m_StepConstants = {};
	ivec2 m_Size = ivec2(0, 0);
	ivec2 m_TargetSize = ivec2(0, 0);
	LMode m_Mode = LMode::FIRE;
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
