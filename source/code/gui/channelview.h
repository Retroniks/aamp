// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/layout/ui_filllayout.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/gpu/gpu_attribute.h>

class FAudioDriver;
class FMixerDSP_SpectrumAnalyzer;

// Visualization modes
enum class AVisualization
{
	OFF,
	BARS,
	BARS_WITH_PEAK,
	STRIPE,
	SPECTRUM,
	SPECTRUM_WITH_PEAK
};

// ----------------------------------------------------------------
// Class:		APatternVis
// Description:	N/A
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
	void Update(const FModuleSong*, const FModuleState&);

	int GetNumRows() const { return m_nRows; }
	int GetNumChannels() const { return m_nChannels; }
	const char* GetNoteText(int iNote) const { return m_Notes[iNote].m_aText; }

private:
	FArray<ANote> m_Notes;
	int m_iPattern;
	int m_nChannels;
	int m_nRows;
};

// ----------------------------------------------------------------
// Class:		AChannelView
// Description:	N/A
// ----------------------------------------------------------------
class AChannelView : public FFillLayout
{
	F_CLASS_DECLARE(AChannelView, FFillLayout);

	struct LChannelVisInfo
	{
		LChannelVisInfo() { FMemory::Zero(*this); }

		int m_aSmoothEnvelope[2];
		float32 m_aPeak[2];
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
		const FColor32& Vis0;
		const FColor32& Vis1;
		const FColor32& ChannelOn;
		const FColor32& ChannelOff;
		const FColor32& ChannelMuted;
		const FColor32& Bg0;
		const FColor32& Bg1;
	};

	struct LMetrics
	{
		// Width of one channel column, already scaled by the style sheet
		int m_ColumnWidth;
		// Font size, already scaled by the style sheet
		int m_FontSize;
		// Scale to apply to the remaining unscaled pixel values
		float32 m_DisplayScale;
	};

public:
	AChannelView();

	void Initialize(FAudioDriver* pAudioDriver, FModuleAudioPlayer*, const FModuleInfo*);
	void UpdatePlayerState();
	void SetVisualization(AVisualization Visualization);
	void SetSpectrumAnalyzer(FMixerDSP_SpectrumAnalyzer* pAnalyzer) { m_pSpectrumAnalyzer = pAnalyzer; }

	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	virtual bool OnMouseMove(const FInputState&) override;

	const FModuleState& GetState() const { return m_FrameVis.m_State; }

private:
	int GetColumnWidth() const;
	void PaintBackground(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	void PaintVisualization(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	void PaintSpectrum(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics, const LColors& Colors) const;
	void PaintText(FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const FFont* pFont, const LMetrics& Metrics, const LColors& Colors) const;

private:
	FAudioDriver* m_pAudioDriver = nullptr;
	FMixerDSP_SpectrumAnalyzer* m_pSpectrumAnalyzer = nullptr;
	FModuleAudioPlayer* m_pPlayer = nullptr;
	FModuleInfo const* m_pInfo = nullptr;
	FGpuGraphicsAttrib m_Attrib;
	FGpuGraphicsAttrib m_SpectrumAttrib;
	AVisualization m_Visualization = AVisualization::OFF;
	APatternVis m_PatternVis;
	FModuleVisFrame m_FrameVis;

	bool m_bPlaying = false;
	bool m_bSoloing = false;

	mutable FArray<LChannelVisInfo> m_ChannelVisInfo;
	mutable FArray<LSpectrumPeak> m_SpectrumPeaks;
};
