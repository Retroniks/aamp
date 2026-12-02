// ----------------------------------------------------------------
// File: pixeleffect.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/stepinfo.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/raster/bitmaptools.h>
#include <framework/graphics/renderer/rendercontext.h>
#include <framework/audio/dsp/dsp_spectrumanalyzer.h>
#include "pixeleffect.h"

static constexpr int PIXEL_SIZE = 3;			// Size of a cell in pixels at display scale 1
static constexpr int FEED_ROWS = 2;				// Feed rows at the grid edge, hidden outside the view
static constexpr int MAX_STEPS = 4;				// Most steps in one frame, so stalls do not burst
static constexpr int TARGET_ALIGN = 64;			// Targets grow by this many cells and never shrink

// ----------------------------------------------------------------
// Struct:		APixelPaletteKey
// Description:	Palette color at an energy
// ----------------------------------------------------------------
struct APixelPaletteKey
{
	float32 m_Energy;
	uint8 m_aColor[4];
};

// ----------------------------------------------------------------
// Struct:		APixelModeInfo
// Description:	Palette and tuning of a mode
// ----------------------------------------------------------------
struct APixelModeInfo
{
	// Palette keys and their number
	const APixelPaletteKey* m_pPaletteKeys;
	// Number of palette keys
	int m_nPaletteKeys;
	// Step shader combination, the bits of the shader flags
	uint32 m_ShaderCombination;
	// Decay time of the energy, higher decays slower
	float32 m_DecayTime;
	// Steps per second, sets how fast the energy moves
	float32 m_StepRate;
	// Energy of a lit cell in the feed rows
	float32 m_SparkEnergy;
	// Lit cell chance per unit of spectrum magnitude
	float32 m_SpectrumGain;
	// Lit cell chance per unit of channel level
	float32 m_LevelGain;
};

// Fire palette keys, low to high, sRGB and alpha
static constexpr APixelPaletteKey FIRE_PALETTE_KEYS[] =
{
	{ 0.00f, {  72,  72,  72,   0 } },	// Smoke faded out
	{ 0.10f, {  88,  88,  88, 112 } },	// Smoke
	{ 0.22f, { 112,  24,   8, 208 } },	// Embers
	{ 0.38f, { 224,  40,   0, 255 } },	// Red
	{ 0.60f, { 255, 152,   0, 255 } },	// Orange
	{ 0.82f, { 255, 236,  72, 255 } },	// Yellow
	{ 1.00f, { 255, 255, 255, 255 } },	// White
};
F_ASSERT_STATIC(FIRE_PALETTE_KEYS[0].m_Energy == 0.0f && FIRE_PALETTE_KEYS[F_ARRAY_LENGTH(FIRE_PALETTE_KEYS) - 1].m_Energy == 1.0f);

// Waterfall palette keys, low to high, sRGB and alpha
static constexpr APixelPaletteKey WATERFALL_PALETTE_KEYS[] =
{
	{ 0.00f, {  20,  80, 200,   0 } },	// Blue mist faded out
	{ 0.12f, {  24,  90, 214,  64 } },	// Blue mist
	{ 0.25f, {  32,  84, 232, 128 } },	// Deep water
	{ 0.50f, {  64, 128, 255, 192 } },	// Water
	{ 0.75f, { 128, 196, 255, 255 } },	// Light water
	{ 1.00f, { 255, 255, 255, 255 } },	// Foam
};
F_ASSERT_STATIC(WATERFALL_PALETTE_KEYS[0].m_Energy == 0.0f && WATERFALL_PALETTE_KEYS[F_ARRAY_LENGTH(WATERFALL_PALETTE_KEYS) - 1].m_Energy == 1.0f);

// Modes in the order of APixelMode
static constexpr APixelModeInfo MODES[] =
{
	// Fire
	{
		FIRE_PALETTE_KEYS,
		F_ARRAY_LENGTH(FIRE_PALETTE_KEYS),
		0,
		0.67f,
		30.0f,
		1.5f,
		3.0f,
		1.0f
	},

	// Waterfall
	{
		WATERFALL_PALETTE_KEYS,
		F_ARRAY_LENGTH(WATERFALL_PALETTE_KEYS),
		1,
		3.6f,
		60.0f,
		1.5f,
		3.0f,
		1.0f
	}
};
F_ASSERT_STATIC(F_ARRAY_LENGTH(MODES) == APixelEffect::NUM_MODES);

// ----------------------------------------------------------------
// Function:	GetModeIndex
// Description:	N/A
// ----------------------------------------------------------------
static int GetModeIndex(APixelMode Mode)
{
	const int iMode = int(Mode);
	F_ASSERT(iMode >= 0 && iMode < APixelEffect::NUM_MODES);
	return iMode;
}

// ----------------------------------------------------------------
// Function:	APixelEffect
// Description:	Here since the targets are incomplete types
// ----------------------------------------------------------------
APixelEffect::APixelEffect() = default;

// ----------------------------------------------------------------
// Function:	~APixelEffect
// Description:	N/A
// ----------------------------------------------------------------
APixelEffect::~APixelEffect()
{
	Release();
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	Flips the target at once since paint comes first
// ----------------------------------------------------------------
void APixelEffect::Update(const FStepInfo& StepInfo, const ivec2& AreaSize, int DisplayScale, APixelMode Mode)
{
	if (AreaSize.x <= 0 || AreaSize.y <= 0)
		return;

	// Old energy is meaningless in the new mode
	if (Mode != m_Mode)
	{
		m_Mode = Mode;
		m_bClearPending = true;
	}

	const APixelModeInfo& Info = MODES[GetModeIndex(m_Mode)];

	m_PixelSize = FMax(1, PIXEL_SIZE * DisplayScale);
	m_Size = ivec2(FMath::DivideCeil(AreaSize.x, m_PixelSize), FMath::DivideCeil(AreaSize.y, m_PixelSize) + FEED_ROWS);

	// Take back steps that no render ran
	m_iCurrent ^= m_nPendingSteps & 1;

	m_StepTime = FMin(m_StepTime + StepInfo.GetDeltaTime32(), float32(MAX_STEPS) / Info.m_StepRate);
	m_nPendingSteps = int(m_StepTime * Info.m_StepRate);
	m_StepTime -= float32(m_nPendingSteps) / Info.m_StepRate;
	m_iCurrent ^= m_nPendingSteps & 1;

	m_StepConstants.m_Grid.x = m_Size.x;
	m_StepConstants.m_Grid.y = m_Size.y;

	// Decay per step, scaled by the visible rows
	// Only a level feed has a channel pitch
	m_StepConstants.m_Params.x = 1.0f / (Info.m_DecayTime * float32(m_Size.y - FEED_ROWS));
	m_StepConstants.m_Params.y = m_StepConstants.m_Levels.x > 0.0f ? Info.m_LevelGain : Info.m_SpectrumGain;
	m_StepConstants.m_Params.z = Info.m_SparkEnergy;
	m_StepConstants.m_Params.w = float32(m_PixelSize);
}

// ----------------------------------------------------------------
// Function:	FeedSpectrum
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::FeedSpectrum(const FMixerDSP_SpectrumAnalyzer& Analyzer)
{
	const int nBars = FMin(Analyzer.GetNumBars(), MAX_MAGNITUDES);
	for (int iBar = 0; iBar < MAX_MAGNITUDES; iBar++)
		m_StepConstants.m_aMagnitudes[iBar >> 2][iBar & 3] = iBar < nBars ? Analyzer.GetBar(iBar) : 0.0f;

	m_StepConstants.m_Grid.z = nBars;
	m_StepConstants.m_Levels = vec4(0.0f, 0.0f, 0.0f, 0.0f);
}

// ----------------------------------------------------------------
// Function:	FeedLevels
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::FeedLevels(const float32* pLevels, int nChannels, int ChannelPitch, int LeftBarX, int RightBarX, int BarWidth)
{
	const int nLevels = FMin(nChannels * 2, MAX_MAGNITUDES);
	for (int iLevel = 0; iLevel < MAX_MAGNITUDES; iLevel++)
		m_StepConstants.m_aMagnitudes[iLevel >> 2][iLevel & 3] = iLevel < nLevels ? pLevels[iLevel] : 0.0f;

	m_StepConstants.m_Grid.z = nLevels;
	m_StepConstants.m_Levels = vec4(float32(ChannelPitch), float32(LeftBarX), float32(RightBarX), float32(BarWidth));
}

// ----------------------------------------------------------------
// Function:	StopFeed
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::StopFeed()
{
	m_StepConstants.m_Grid.z = 0;
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	Canvas reads the attribs after this
// ----------------------------------------------------------------
void APixelEffect::Render(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad)
{
	if (m_Size.x == 0)
		return;

	if (m_Size.x > m_TargetSize.x || m_Size.y > m_TargetSize.y)
		Resize(pRC->GetGpuContext());

	// Render runs after the previous frame has finished using these textures
	if (m_PaletteHue != m_Hue)
	{
		for (FGpuGraphicsAttrib& rAttrib : m_aPaintAttribs)
			rAttrib.SetTexture(1, nullptr, F_GPU_SAMPLER_NEAREST_CLAMP);
		for (FUniquePtr<FGpuTexture>& rTexture : m_aPaletteTextures)
			rTexture.Reset();

		m_iPaletteMode = -1;
		m_PaletteHue = m_Hue;
	}

	if (m_iPaletteMode != GetModeIndex(m_Mode))
		BindPalette(pRC->GetGpuContext());

	if (m_bClearPending)
	{
		for (const FUniquePtr<FGpuFramebuffer>& Target : m_aTargets)
		{
			pRC->BeginRender(iPass, Target.GetPtr(), 0, F_GPU_CLEAR_COLOR);
			pRC->EndRender(iPass);
		}

		m_bClearPending = false;
	}

	const APixelModeInfo& Info = MODES[GetModeIndex(m_Mode)];

	int iSource = m_iCurrent ^ (m_nPendingSteps & 1);
	for (int iStep = 0; iStep < m_nPendingSteps; iStep++)
	{
		LStepConstants* pConstants = pRC->Alloc<LStepConstants>(m_StepConstants);
		pConstants->m_Grid.w = int32(m_StepSeed++);

		FGpuGraphicsAttrib* pAttrib = pRC->AllocGraphicsAttrib();
		pAttrib->SetShader("pixeleffect_step", Info.m_ShaderCombination);
		pAttrib->SetShaderConstants(0, pConstants, sizeof(LStepConstants));
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION);
		pAttrib->SetTexture(0, m_aTargets[iSource]->GetColorAttachment(0), F_GPU_SAMPLER_NEAREST_CLAMP);
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);

		pRC->BeginRender(iPass, m_aTargets[iSource ^ 1].GetPtr(), 0);
		pRC->RenderGeometry(iPass, 0, pAttrib, pUnitQuad);
		pRC->EndRender(iPass);

		iSource ^= 1;
	}

	m_nPendingSteps = 0;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::Paint(FCanvas* pCanvas, const FCanvasRect& AreaRect) const
{
	// Nothing to paint before the first update
	if (m_Size.x == 0)
		return;

	// Feed rows hang outside the area and are clipped
	const ivec2 PaintSize = m_Size * m_PixelSize;
	const int Top = m_Mode == APixelMode::WATERFALL ? AreaRect.GetTop() - FEED_ROWS * m_PixelSize : AreaRect.GetBottom() + FEED_ROWS * m_PixelSize - PaintSize.y;
	const FCanvasRect Rect(AreaRect.GetLeft(), Top, AreaRect.GetLeft() + PaintSize.x, Top + PaintSize.y);

	pCanvas->PushViewport(AreaRect);
	pCanvas->PaintCustom(Rect, FCanvasRect(0, 0, m_Size.x, m_Size.y), &m_aPaintAttribs[m_iCurrent]);
	pCanvas->PopViewport();
}

// ----------------------------------------------------------------
// Function:	Release
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::Release()
{
	for (int i = 0; i < 2; i++)
	{
		m_aPaintAttribs[i].ClearTextures();
		m_aTargets[i].Reset();
	}

	for (FUniquePtr<FGpuTexture>& rTexture : m_aPaletteTextures)
		rTexture.Reset();

	m_Size = ivec2(0, 0);
	m_TargetSize = ivec2(0, 0);
	m_StepTime = 0.0f;
	m_nPendingSteps = 0;
	m_iCurrent = 0;
	m_iPaletteMode = -1;
	m_bClearPending = false;
}

// ----------------------------------------------------------------
// Function:	Resize
// Description:	Follows the UI framebuffer
// ----------------------------------------------------------------
void APixelEffect::Resize(FGpuContext* pContext)
{
	m_TargetSize = ivec2(FMax(m_TargetSize.x, FAlignUp(m_Size.x, TARGET_ALIGN)), FMax(m_TargetSize.y, FAlignUp(m_Size.y, TARGET_ALIGN)));

	for (int i = 0; i < 2; i++)
	{
		m_aTargets[i].Reset(new FGpuFramebuffer);
		m_aTargets[i]->Create(pContext, m_TargetSize.x, m_TargetSize.y);
		m_aTargets[i]->AttachTexture(F_GPU_TEXTURE_FORMAT_R16F);

		FGpuGraphicsAttrib& rAttrib = m_aPaintAttribs[i];
		rAttrib.SetShader("pixeleffect");
		rAttrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
		rAttrib.SetTexture(0, m_aTargets[i]->GetColorAttachment(0), F_GPU_SAMPLER_NEAREST_CLAMP);
	}

	m_iPaletteMode = -1;
	m_bClearPending = true;
}

// ----------------------------------------------------------------
// Function:	BindPalette
// Description:	N/A
// ----------------------------------------------------------------
void APixelEffect::BindPalette(FGpuContext* pContext)
{
	const int iMode = GetModeIndex(m_Mode);
	const APixelModeInfo& Info = MODES[iMode];
	FUniquePtr<FGpuTexture>& rTexture = m_aPaletteTextures[iMode];

	// Blends linearly between keys
	if (rTexture == nullptr)
	{
		constexpr int PALETTE_ENTRIES = 256;

		FBitmap Palette;
		Palette.Create(FBitmap::FMT_RGBA8_SRGB, PALETTE_ENTRIES, 1);
		uint8* pPalette = static_cast<uint8*>(Palette.GetDataPtr());
		int iKey = 0;

		for (int i = 0; i < PALETTE_ENTRIES; i++)
		{
			const float32 Energy = float32(i) / float32(PALETTE_ENTRIES - 1);
			while (iKey < Info.m_nPaletteKeys - 2 && Energy > Info.m_pPaletteKeys[iKey + 1].m_Energy)
				iKey++;

			const APixelPaletteKey& Key0 = Info.m_pPaletteKeys[iKey];
			const APixelPaletteKey& Key1 = Info.m_pPaletteKeys[iKey + 1];
			const float32 t = FClamp01((Energy - Key0.m_Energy) / (Key1.m_Energy - Key0.m_Energy));

			for (int iChannel = 0; iChannel < 4; iChannel++)
				pPalette[i * 4 + iChannel] = uint8(FMath::RoundToInt32(FMath::Lerp(float32(Key0.m_aColor[iChannel]), float32(Key1.m_aColor[iChannel]), t)));
		}

		// Compensates for hue shift in final blit
		FBitmapTools::ApplyColorTransform(Palette, -float32(m_PaletteHue), 1.0f, vec4(0.0f));

		FGpuTextureDesc Desc;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_SRGB8_A8;
		Desc.m_Width = PALETTE_ENTRIES;
		Desc.m_Height = 1;
		Desc.m_aData[0] = pPalette;
		rTexture.Reset(pContext->CreateTexture(Desc));
	}

	for (FGpuGraphicsAttrib& rAttrib : m_aPaintAttribs)
		rAttrib.SetTexture(1, rTexture.GetPtr(), F_GPU_SAMPLER_NEAREST_CLAMP);

	m_iPaletteMode = iMode;
}
