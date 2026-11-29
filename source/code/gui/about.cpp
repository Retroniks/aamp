// ----------------------------------------------------------------
// File: about.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/stepinfo.h>
#include <framework/base/types/color.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>
#include "../common/common.h"
#include "about.h"

F_CLASS_REGISTER(AAbout);

// Palette colors for cube shader
constexpr FHashKey PALETTE_COLORS[] = { "About0", "About1", "About2", "About3" };

// About text
constexpr const char* ABOUT_TEXT =
	"aamp " A_VERSION "\n"
#if defined(F_CPU_SIMD_SSE) || defined(F_CPU_SIMD_AVX) || defined(F_CPU_SIMD_AVX2) || defined(F_CPU_SIMD_AVX512)
#	if defined(F_CPU_SIMD_SSE)
	"sse4 "
#	endif
#	if defined(F_CPU_SIMD_AVX)
	"avx "
#	endif
#	if defined(F_CPU_SIMD_AVX2)
	"avx2 "
#	endif
#	if defined(F_CPU_SIMD_AVX512)
	"avx512 "
#	endif
	"\n"
#endif
	"\n"
	"Copyright \xC2\xA9 2001 - 2026\n"
	"Marcus Buretorp\n"
	"marcus.buretorp@gmail.com\n"
	"\n"
	"Licensed under MPL 2.0";

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool AAbout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_EffectAttrib.SetShader("cubes");
	m_EffectAttrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
	m_EffectAttrib.SetShaderConstants(1, &m_EffectConstants, sizeof(LEffectConstants));

	m_Flags.Add(FLAG_UPDATE);

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void AAbout::Update(const FStepInfo& StepInfo)
{
	m_Time += StepInfo.GetDeltaTime32();
	Repaint();
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void AAbout::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	F_ASSERT_STATIC(F_ARRAY_LENGTH(PALETTE_COLORS) == F_ARRAY_LENGTH(m_EffectConstants.m_aColors));

	const int Width = Rect.GetWidth();
	const int Height = Rect.GetHeight();

	m_EffectConstants.m_Params = vec4(m_Time, float32(Width), float32(Height), 0.0f);

	for (int i = 0; i < F_ARRAY_LENGTH(PALETTE_COLORS); i++)
		m_EffectConstants.m_aColors[i] = FColorTransfer::ToLinear(pStyleSheet->GetColor(PALETTE_COLORS[i])).ToVec4();

	// Paint cubes
	pCanvas->PaintCustom(Rect, FCanvasRect(0, 0, Width, Height), &m_EffectAttrib);

	// Paint text
	const FStyle& Style = GetStyle(pStyleSheet);
	const int TextStyle = F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle();

	pCanvas->PaintText(GetContentRect(pStyleSheet, Rect), ABOUT_TEXT, pStyleSheet->GetFont(Style), GetTextColor(pStyleSheet), TextStyle);
}

// ----------------------------------------------------------------
// Function:	OnFocusLost
// Description:	N/A
// ----------------------------------------------------------------
void AAbout::OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget)
{
	LSuperClass::OnFocusLost(FocusedWidget);

	CloseWindow(RETURNCODE_DISMISS);
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
void AAbout::Open(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout)
{
	FSharedPtr<AAbout> About = pUI->InstanceLayout("about");
	About->OpenWindow(LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_ANIMATE | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_PASS_THROUGH, false);
}
