// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_filllayout.h>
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
class AChannelView : public FFillLayout
{
	F_CLASS_DECLARE(AChannelView, FFillLayout);

	struct LChannelVisInfo
	{
		LChannelVisInfo() { FMemory::Zero(*this); }

		int m_aSmoothEnvelope[2];
		fp32 m_PeakL;
		fp32 m_PeakR;
		FTime m_PeakLTime;
		FTime m_PeakRTime;
	};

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

	mutable FArrayPOD<LChannelVisInfo> m_ChannelVisInfo;
};
