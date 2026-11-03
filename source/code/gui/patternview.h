// ----------------------------------------------------------------
// File: patternview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/layout/ui_filllayout.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include "patterndata.h"

class FStepInfo;
class FAudioDriver;
class FMixerDSP_SpectrumAnalyzer;

// Visualization modes
enum class AVisualization
{
	OFF,
	LEVELS,
	LEVELS_WITH_PEAK,
	SPECTRUM,
	SPECTRUM_WITH_PEAK,
	STRIPE
};

// ----------------------------------------------------------------
// Class:		APatternView
// Description:	N/A
// ----------------------------------------------------------------
class APatternView : public FFillLayout
{
	F_CLASS_DECLARE(APatternView, FFillLayout);

	struct LChannelVisInfo
	{
		float32 m_aSmoothEnvelope[2] = {};
		float32 m_aPeak[2] = {};
		FTime m_aPeakTime[2];
	};

	struct LSpectrumPeak
	{
		float32 m_Peak = 0.0f;
		FTime m_PeakTime;
	};

	struct LColors
	{
		const FColor32& Note;
		const FColor32& NoteLight;
		const FColor32& NoteCurrent;
		const FColor32& ChannelOn;
		const FColor32& ChannelOff;
		const FColor32& ChannelMuted;
		const FColor32& Border;
		const FColor32& Fill;
		const FColor32& VisualizationLo;
		const FColor32& VisualizationHi;

		const FColor128Linear VisualizationLoLinear;
		const FColor128Linear VisualizationHiLinear;
	};

	struct LColorsLinear
	{
		const FColor32Linear Vis0;
		const FColor32Linear Vis1;
	};

	struct LMetrics
	{
		APatternLayout m_Layout;
		APatternRows m_Rows;
		float32 m_DisplayScale;
	};

	struct LBorderConstants
	{
		ivec4 m_Grid;
		ivec4 m_Rows;
		ivec4 m_Groups;
		ivec4 m_FieldEnds;
		vec4 m_BorderShade;
		vec4 m_FillShade;
	};

public:
	APatternView();
	~APatternView() = default;

	// Attaches the view to a player and resets the per channel state
	void Initialize(FAudioDriver* pAudioDriver, FModuleAudioPlayer*, const FModuleInfo*);
	// Detaches the view from the player and the spectrum analyzer
	void Finalize();

	// Fetches the latest visualization frame from the player and updates the pattern text and spectrum and the levels over the frame time
	void UpdatePlayerState(const FStepInfo&);
	// Selects what is drawn behind the pattern text
	void SetVisualization(AVisualization Visualization);
	// Sets the analyzer that feeds the spectrum modes
	void SetSpectrumAnalyzer(FMixerDSP_SpectrumAnalyzer* pAnalyzer) { m_pSpectrumAnalyzer = pAnalyzer; }

	// Paints borders, visualizations and the visible pattern fields
	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	// Starts soloing the channel under the mouse
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Unmutes all channels after soloing
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Solos the channel under the mouse while the button is down
	virtual bool OnMouseMove(const FInputState&) override;
	// Unmutes all channels when the mouse leaves while soloing, since the release goes to another widget
	virtual void OnMouseLeave(const FInputState&) override;

	// Returns the player state of the last frame
	const FModuleState& GetState() const { return m_FrameVis.m_State; }

private:
	// Smooths the channel envelopes and holds their peaks over the frame time
	void UpdateLevels(float32 DeltaTime);
	// Holds and lets fall the peaks of the spectrum bars over the frame time
	void UpdateSpectrumPeaks(float32 DeltaTime);
	// Starts the highlight on its way to the playing row when the row changes and advances it by the frame time
	void UpdateHighlight(const FDuration& DeltaTime);
	// Returns the fractional row of the highlight as it slides toward the playing row
	float32 GetHighlightPosition() const;
	// Unmutes all channels and ends soloing
	void StopSoloing();
	// Returns the column layout for the arranged width, shared by painting and mouse hit testing
	APatternLayout CalcLayout(int Width) const;
	// Paints a bordered and filled cell quad per visible channel and gutter in one batch
	void PaintBorders(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the level and stripe visualizations
	void PaintVisualization(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the spectrum visualizations across all channels
	void PaintSpectrum(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the highlight brush over the playing row
	void PaintHighlight(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const LMetrics& Metrics) const;
	// Paints the cached fields and row numbers of the visible rows
	void PaintText(FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const FFont* pFont, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints live channel activity and mute indicators above the scrolling rows
	void PaintHeaders(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const FFont* pFont, const LMetrics& Metrics, const LColors& Colors) const;

	// Returns the rectangle of the row number gutter to the left of the channels
	static FCanvasRect GetGutterRect(const FCanvasRect& Rect, const LMetrics& Metrics);
	// Returns the rectangle of a channel column
	static FCanvasRect GetChannelRect(const FCanvasRect& Rect, const LMetrics& Metrics, int iChannel);

private:
	FArray<LChannelVisInfo> m_ChannelVisInfo;
	FArray<LSpectrumPeak> m_SpectrumPeaks;
	FModuleVisFrame m_FrameVis;
	FGpuGraphicsAttrib m_Attrib;
	FGpuGraphicsAttrib m_SpectrumAttrib;
	FGpuGraphicsAttrib m_BorderAttrib;
	mutable LBorderConstants m_BorderConstants;
	FAudioDriver* m_pAudioDriver = nullptr;
	FMixerDSP_SpectrumAnalyzer* m_pSpectrumAnalyzer = nullptr;
	FModuleAudioPlayer* m_pPlayer = nullptr;
	FModuleInfo const* m_pInfo = nullptr;

	APatternVis m_PatternVis;
	AVisualization m_Visualization = AVisualization::OFF;

	FDuration m_HighlightElapsed;
	float32 m_HighlightFrom = 0.0f;
	int m_iHighlightPattern = -1;
	int m_iHighlightRow = -1;

	bool m_bPlaying = false;
	bool m_bSoloing = false;
};
