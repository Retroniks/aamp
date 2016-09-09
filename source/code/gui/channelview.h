// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

class FModuleAudioPlayer;

// ----------------------------------------------------------------
// Class:		AMainFrame
// Description: N/A
// ----------------------------------------------------------------
class AChannelView : public FWidget
{
	F_CLASS_DECLARE(AChannelView, FWidget);

public:
	AChannelView() : m_pPlayer(nullptr), m_pInfo(nullptr) { }

	void Initialize(const FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo);

	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
};
