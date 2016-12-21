// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_flowlayout.h>
#include <framework/gpu/gpu_attribute.h>
#include <framework/audio/mod/mod_audioplayer.h>

// Visualization modes
enum
{
	A_VIS_BAR		= F_BIT(0),
	A_VIS_PEAK		= F_BIT(1),
	A_VIS_STRIPE	= F_BIT(2)
};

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
	void UpdatePlayerState();
	void SetVisualization(int Visualization) { m_Visualization = Visualization; }

	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;

	const FModuleFlowState& GetFlowState() const { return m_FlowState; }

private:
	const FModuleAudioPlayer* m_pPlayer;
	const FModuleInfo* m_pInfo;
	FGpuAttrib m_Attrib;
	int m_Visualization;

	bool m_bPlaying;
	APatternVis m_PatternVis;
	FModuleFlowState m_FlowState;
	FModuleAudioPlayer::LChannelInfo m_aChannelInfo[F_MOD_MAX_CHANNELS];

	mutable FColor32 m_ColorRow;
	mutable FColor32 m_ColorRowLight;
	mutable FColor32 m_ColorRowPlaying;
	mutable FColor32 m_ColorVisualization;
	mutable FColor32 m_ColorChannelBackground0;
	mutable FColor32 m_ColorChannelBackground1;
};

// ----------------------------------------------------------------
// Class:		AChannelWidget
// Description: N/A
// ----------------------------------------------------------------
class AChannelWidget : public FWidget
{
	F_CLASS_DECLARE(AChannelWidget, FWidget);

public:
	AChannelWidget() : m_pView(nullptr), m_iChannel(-1), m_PeakL(0), m_PeakR(0) { FMemory::Zero(m_aSmoothEnvelope); }

	void Initialize(const AChannelView*, int iChannel);

	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	const AChannelView* m_pView;
	int m_iChannel;
	mutable int m_aSmoothEnvelope[2];
	mutable fp32 m_PeakL;
	mutable fp32 m_PeakR;
	mutable FTime m_PeakLTime;
	mutable FTime m_PeakRTime;
};
