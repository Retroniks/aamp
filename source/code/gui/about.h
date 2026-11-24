// ----------------------------------------------------------------
// File: about.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec4.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/widget/ui_popupwindow.h>

// ----------------------------------------------------------------
// Class:		AAbout
// Description:	N/A
// ----------------------------------------------------------------
class AAbout : public FPopupWindow
{
	F_CLASS_DECLARE(AAbout, FPopupWindow);

	struct LEffectConstants
	{
		vec4 m_Params;		// time in seconds, width, height, unused
		vec4 m_aColors[4];	// Linear palette colors
	};

public:
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Advances the effect and repaints
	virtual void Update(const FStepInfo&) override;
	// Paints the effect with the text over it
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Closes the window when the focus moves away
	virtual void OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget) override;

	// Open window without waiting for it to close
	static void Open(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout);

private:
	FGpuGraphicsAttrib m_EffectAttrib;
	mutable LEffectConstants m_EffectConstants = {};
	float32 m_Time = 0.0f;
};
