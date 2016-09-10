// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_flowlayout.h>

class FModuleAudioPlayer;

// ----------------------------------------------------------------
// Class:		AChannelWidget
// Description: N/A
// ----------------------------------------------------------------
class AChannelWidget : public FWidget
{
	F_CLASS_DECLARE(AChannelWidget, FWidget);

public:
	AChannelWidget() : m_pPlayer(nullptr), m_pInfo(nullptr), m_iChannel(-1) { }

	void Initialize(const FModuleAudioPlayer*, const FModuleInfo*, int iChannel);

	virtual void OnPaint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
	int m_iChannel;
};

// ----------------------------------------------------------------
// Class:		AChannelView
// Description: N/A
// ----------------------------------------------------------------
class AChannelView : public FFlowLayoutHorizontal
{
	F_CLASS_DECLARE(AChannelView, FWidget);

public:
	AChannelView() : m_pPlayer(nullptr), m_pInfo(nullptr) { }

	void Initialize(const FModuleAudioPlayer*, const FModuleInfo*);

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
};
