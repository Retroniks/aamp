// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_flowlayout.h>
#include <framework/gpu/gpu_attribute.h>
#include <framework/audio/mod/mod_audioplayer.h>

// ----------------------------------------------------------------
// Class:		APatternVis
// Description: N/A
// ----------------------------------------------------------------
class APatternVis
{
public:
	struct ANote
	{
		char m_aText[4];
	};

	APatternVis() { Clear(); }

	void Clear();
	void Update(const FModuleSong*, const FModuleFlowState&);

	int GetNumRows() const { return m_nRows; }
	int GetNumChannels() const { return m_nChannels; }
	const char* GetNoteText(int iNote) const { return m_Notes[iNote].m_aText; }

private:
	FArrayPOD<ANote> m_Notes;
	int m_iPattern;
	int m_nChannels;
	int m_nRows;
};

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

	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	virtual void OnPaint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;

	const FModuleFlowState& GetFlowState() const { return m_FlowState; }

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
	FGpuAttrib m_Attrib;

	mutable FColor32 m_ColorRow;
	mutable FColor32 m_ColorRowLight;
	mutable FColor32 m_ColorRowPlaying;
	mutable FColor32 m_ColorVUMeter;
	mutable FColor32 m_ColorChannelFrame;

	mutable APatternVis m_PatternVis;
	mutable FModuleFlowState m_FlowState;
	mutable FModuleAudioPlayer::LChannelInfo m_aChannelInfo[F_MOD_MAX_CHANNELS];
};

// ----------------------------------------------------------------
// Class:		AChannelWidget
// Description: N/A
// ----------------------------------------------------------------
class AChannelWidget : public FWidget
{
	F_CLASS_DECLARE(AChannelWidget, FWidget);

public:
	AChannelWidget() : m_pView(nullptr), m_iChannel(-1), m_VolumeL(0), m_VolumeR(0) { }

	void Initialize(const AChannelView*, int iChannel);

	virtual void OnPaint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	const AChannelView* m_pView;
	int m_iChannel;
	mutable int m_VolumeL;
	mutable int m_VolumeR;
};
