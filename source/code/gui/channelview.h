// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_flowlayout.h>
#include <framework/gpu/gpu_attribute.h>

class FModuleAudioPlayer;

// ----------------------------------------------------------------
// Class:		AChannelView
// Description: N/A
// ----------------------------------------------------------------
class AChannelView : public FFlowLayoutHorizontal
{
	F_CLASS_DECLARE(AChannelView, FFlowLayoutHorizontal);

	friend class AChannelWidget;

public:
	AChannelView();

	void Initialize(const FModuleAudioPlayer*, const FModuleInfo*);

	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
	FGpuAttrib m_Attrib;
};

// ----------------------------------------------------------------
// Class:		AChannelWidget
// Description: N/A
// ----------------------------------------------------------------
class AChannelWidget : public FWidget
{
	F_CLASS_DECLARE(AChannelWidget, FWidget);

public:
	AChannelWidget() : m_pView(nullptr), m_iChannel(-1), m_VolumeL(0), m_VolumeR(0), m_NoteCache(0) { }

	void Initialize(const AChannelView*, int iChannel);

	virtual void OnPaint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	const AChannelView* m_pView;
	int m_iChannel;
	mutable int m_VolumeL;
	mutable int m_VolumeR;
	mutable int m_NoteCache;
};
