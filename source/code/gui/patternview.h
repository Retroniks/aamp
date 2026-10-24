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
// Class:		APatternVis
// Description:	N/A
// ----------------------------------------------------------------
class APatternVis
{
public:
	struct ANote
	{
		char m_aText[4];
		char m_aEffect[4];
	};

	// Forgets the cached pattern
	void Clear();
	// Rebuilds the note and effect text when the playing pattern changes
	void Update(const FModuleSong*, const FModuleState&);

	// Returns the number of rows in the cached pattern
	F_INLINE int GetNumRows() const { return m_nRows; }
	// Returns the number of channels in the cached pattern
	F_INLINE int GetNumChannels() const { return m_nChannels; }
	// Returns the note text of the cell
	F_INLINE const char* GetNoteText(int iNote) const { return m_Notes[iNote].m_aText; }
	// Returns the effect text of the cell or 00 when it has no effect
	F_INLINE const char* GetEffectText(int iNote) const { return HasEffect(iNote) ? m_Notes[iNote].m_aEffect : "00"; }
	// Returns true if the cell has an effect
	F_INLINE bool HasEffect(int iNote) const { return m_Notes[iNote].m_aEffect[0] != 0; }

private:
	FArray<ANote> m_Notes;
	int m_iPattern = -1;
	int m_nChannels = 0;
	int m_nRows = 0;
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
		const FColor32& Vis0;
		const FColor32& Vis1;
		const FColor32& ChannelOn;
		const FColor32& ChannelOff;
		const FColor32& ChannelMuted;
		const FColor32& Bg0;
		const FColor32& Bg1;
	};

	struct LLayout
	{
		int m_GutterWidth;
		int m_NoteWidth;
		int m_ColumnWidth;
		bool m_bShowEffect;
	};

	struct LMetrics
	{
		LLayout m_Layout;
		int m_CharWidth;
		int m_FontSize;
		float32 m_DisplayScale;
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

	// Paints the visualization and the pattern text of the current row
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
	// Unmutes all channels and ends soloing
	void StopSoloing();
	// Returns the width of the note column from the style sheet
	int GetColumnWidth() const;
	// Returns the column layout for the arranged width, shared by painting and mouse hit testing
	LLayout CalcLayout(int Width) const;
	// Paints the channel backgrounds
	void PaintBackground(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the level and stripe visualizations
	void PaintVisualization(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the spectrum visualizations across all channels
	void PaintSpectrum(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics, const LColors& Colors) const;
	// Paints the row numbers and the note and effect text of the visible rows and the channel numbers
	void PaintText(FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const FFont* pFont, const LMetrics& Metrics, const LColors& Colors) const;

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
	FAudioDriver* m_pAudioDriver = nullptr;
	FMixerDSP_SpectrumAnalyzer* m_pSpectrumAnalyzer = nullptr;
	FModuleAudioPlayer* m_pPlayer = nullptr;
	FModuleInfo const* m_pInfo = nullptr;

	APatternVis m_PatternVis;
	AVisualization m_Visualization = AVisualization::OFF;

	bool m_bPlaying = false;
	bool m_bSoloing = false;
};
