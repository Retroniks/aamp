// ----------------------------------------------------------------
// File: patternview.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/base/time/stepinfo.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include <framework/input/inputdrv.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/audio/dsp/dsp_spectrumanalyzer.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/base/types/color.h>
#include "patternview.h"

F_CLASS_REGISTER(APatternView);

// Time the highlight takes to slide to the next row
static constexpr FDuration HIGHLIGHT_SLIDE_TIME = FDuration::FromMillisecondsI64(32);

// ----------------------------------------------------------------
// Function:	ScaleToDisplay
// Description:	Scales a value expressed in unscaled pixels to the display scale
// ----------------------------------------------------------------
F_INLINE static int ScaleToDisplay(int Value, float32 DisplayScale)
{
	return FMax(1, FMath::RoundToInt32(float32(Value) * DisplayScale));
}

// ----------------------------------------------------------------
// Function:	UnscaleFromDisplay
// Description:	Converts a scaled pixel size back to unscaled units, for texture coordinates
// ----------------------------------------------------------------
F_INLINE static int UnscaleFromDisplay(int Value, float32 DisplayScale)
{
	return FMax(1, FMath::RoundToInt32(float32(Value) / DisplayScale));
}

// ----------------------------------------------------------------
// Function:	PeakFalloff
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE static float32 PeakFalloff(const FTime& Time, const FTime& PeakTime)
{
	const float64 f = FMax(0.0, (Time - PeakTime).ToSecondsF64() - 0.5);
	return float32(60.0 * f*f*f*f);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	APatternView
// Description:	N/A
// ----------------------------------------------------------------
APatternView::APatternView()
{
	m_Attrib.SetShader("vu");
	m_Attrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);

	m_SpectrumAttrib.SetShader("vu", 1);
	m_SpectrumAttrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);

	m_BorderAttrib.SetShader("pattern");
	m_BorderAttrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
	m_BorderAttrib.SetShaderConstants(1, &m_BorderConstants, sizeof(m_BorderConstants));
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::Initialize(FAudioDriver* pAudioDriver, FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo)
{
	m_pAudioDriver = pAudioDriver;
	m_pPlayer = pPlayer;
	m_bPlaying = false;
	m_pInfo = pInfo;
	m_PatternVis.Clear();
	m_SpectrumPeaks.Clear();

	if (pPlayer)
		m_ChannelVisInfo.SetNum(pPlayer->GetNumChannels());
	else
		m_ChannelVisInfo.Clear();
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::Finalize()
{
	m_pAudioDriver = nullptr;
	m_pSpectrumAnalyzer = nullptr;
	m_pPlayer = nullptr;
	m_bPlaying = false;
	m_PatternVis.Clear();
	m_SpectrumPeaks.Clear();
	m_ChannelVisInfo.Clear();
}

// ----------------------------------------------------------------
// Function:	UpdatePlayerState
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdatePlayerState(const FStepInfo& StepInfo)
{
	const bool bWasPlaying = m_bPlaying;
	const float32 DeltaTime = StepInfo.GetDeltaTime32();

	// The pixel effect is freed here rather than when the mode changes, since a paint earlier in the frame may still refer to it
	if (!UsesPixelEffect() && m_PixelEffect.IsAllocated())
		m_PixelEffect.Release();

	m_bPlaying = false;

	if (m_pPlayer && m_pPlayer->IsPlaying())
	{
		const auto SampleClock = m_pAudioDriver->GetMixer().GetSampleClock();

		m_bPlaying = m_pPlayer->UpdateVisualization(SampleClock, m_FrameVis);

		if (m_bPlaying)
		{
			m_PatternVis.Update(m_pPlayer->GetSong(), m_FrameVis.m_State);
			UpdateHighlight(StepInfo.GetDeltaTime());

			if (m_Visualization == AVisualization::LEVELS || m_Visualization == AVisualization::LEVELS_WITH_PEAK || m_Visualization == AVisualization::STRIPE || UsesPixelLevels())
				UpdateLevels(DeltaTime);

			if (m_pSpectrumAnalyzer && UsesSpectrum())
			{
				m_pSpectrumAnalyzer->Compute();
				UpdateSpectrumPeaks(DeltaTime);
			}

			if (UsesPixelEffect())
				UpdatePixelEffect(StepInfo);
		}

		if (m_bPlaying != bWasPlaying)
			Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	SetVisualization
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::SetVisualization(AVisualization Visualization)
{
	m_Visualization = Visualization;

	if (m_pSpectrumAnalyzer)
		m_pSpectrumAnalyzer->SetEnabled(UsesSpectrum());
}

// ----------------------------------------------------------------
// Function:	ReleaseGpuResources
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::ReleaseGpuResources()
{
	m_PixelEffect.Release();
}

// ----------------------------------------------------------------
// Function:	RenderOffscreen
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::RenderOffscreen(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad)
{
	if (UsesPixelEffect())
		m_PixelEffect.Render(pRC, iPass, pUnitQuad);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	if (!m_bPlaying)
		return;

	const FCanvasRect InnerRect = GetPatternRect(pStyleSheet, Rect);
	if (InnerRect.GetWidth() <= 0 || InnerRect.GetHeight() <= 0)
		return;

	F_ASSERT(m_pPlayer != nullptr);

	const FModuleState& State = m_FrameVis.m_State;
	const FStyle& Style = GetStyle(pStyleSheet);
	const FFont* pFont = pStyleSheet->GetFont(Style);
	const int TextStyle = F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER | F_TEXTSTYLE_CACHE | Style.GetTextStyle();
	const int nChannels = m_ChannelVisInfo.GetNum();

	const APatternLayout Layout = CalcLayout(InnerRect.GetWidth());
	const LMetrics Metrics = {
		Layout,
		APatternRows::Calculate(InnerRect.GetHeight(), Layout, State, m_PatternVis.GetNumRows()),
		GetUserInterface()->GetDisplayScale(),
	};

	const LColors Colors = {
		pStyleSheet->GetColor("PatternNotePlayed"),
		pStyleSheet->GetColor("PatternNotePlayedLight"),
		pStyleSheet->GetColor("PatternNoteCurrent"),
		pStyleSheet->GetColor("PatternNoteNext"),
		pStyleSheet->GetColor("PatternNoteNextLight"),
		pStyleSheet->GetColor("ChannelOn"),
		pStyleSheet->GetColor("ChannelOff"),
		pStyleSheet->GetColor("ChannelMuted"),
		pStyleSheet->GetColor("PatternBorder"),
		pStyleSheet->GetColor("PatternFill"),
		pStyleSheet->GetColor("VisualizationLo"),
		pStyleSheet->GetColor("VisualizationHi"),

		FColorTransfer::ToLinear(pStyleSheet->GetColor("VisualizationLo")),
		FColorTransfer::ToLinear(pStyleSheet->GetColor("VisualizationHi")),
	};

	pCanvas->PushViewport(InnerRect);
	PaintBorders(pCanvas, InnerRect, nChannels, Metrics, Colors);

	pCanvas->NewLayer();
	PaintChannelSeparators(pStyleSheet, pCanvas, InnerRect, nChannels, Metrics);
	PaintHighlight(pStyleSheet, pCanvas, InnerRect, State, nChannels, Metrics);
	PaintText(pStyleSheet, pCanvas, InnerRect, State, nChannels, pFont, TextStyle, Metrics, Colors);
	PaintHeaders(pCanvas, InnerRect, nChannels, pFont, TextStyle, Metrics, Colors);

	pCanvas->NewLayer();
	PaintVisualization(pCanvas, InnerRect, nChannels, Metrics, Colors);
	PaintSpectrum(pCanvas, InnerRect, Metrics, Colors);
	PaintPixelEffect(pCanvas, InnerRect, Metrics);
	pCanvas->PopViewport();

	Repaint();
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	return OnMouseMove(InputState);
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_1 && m_bSoloing)
		StopSoloing();

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::OnMouseMove(const FInputState& InputState)
{
	if (m_pPlayer != nullptr && InputState.IsDown(F_INPUT_MOUSE_1))
	{
		const FCanvasRect Rect = GetPatternRect(GetUserInterface()->GetStyleSheet(), GetArranged().GetRect());
		const ivec2 MousePosition = InputState.GetMousePosition();
		int iSoloChannel = -1;
		if (Rect.Overlaps(MousePosition))
			iSoloChannel = CalcLayout(Rect.GetWidth()).GetChannelAt(MousePosition.x - Rect.GetLeft());

		if (iSoloChannel >= 0 && iSoloChannel < m_ChannelVisInfo.GetNum())
		{
			for (int iChannel = m_ChannelVisInfo.GetNum(); iChannel--;)
				m_pPlayer->SetChannelMute(iChannel, iChannel != iSoloChannel);

			m_bSoloing = true;
		}
		else
		{
			StopSoloing();
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::OnMouseLeave(const FInputState&)
{
	if (m_bSoloing)
		StopSoloing();
}

// ----------------------------------------------------------------
// Function:	UsesSpectrum
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::UsesSpectrum() const
{
	return m_Visualization == AVisualization::SPECTRUM || m_Visualization == AVisualization::SPECTRUM_WITH_PEAK || m_Visualization == AVisualization::FIRE_SPECTRUM || m_Visualization == AVisualization::WATERFALL_SPECTRUM;
}

// ----------------------------------------------------------------
// Function:	UsesPixelEffect
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::UsesPixelEffect() const
{
	return m_Visualization == AVisualization::FIRE_LEVELS || m_Visualization == AVisualization::FIRE_SPECTRUM || m_Visualization == AVisualization::WATERFALL_LEVELS || m_Visualization == AVisualization::WATERFALL_SPECTRUM;
}

// ----------------------------------------------------------------
// Function:	UsesPixelLevels
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::UsesPixelLevels() const
{
	return m_Visualization == AVisualization::FIRE_LEVELS || m_Visualization == AVisualization::WATERFALL_LEVELS;
}

// ----------------------------------------------------------------
// Function:	GetPixelMode
// Description:	N/A
// ----------------------------------------------------------------
APixelMode APatternView::GetPixelMode() const
{
	return m_Visualization == AVisualization::WATERFALL_LEVELS || m_Visualization == AVisualization::WATERFALL_SPECTRUM ? APixelMode::WATERFALL : APixelMode::FIRE;
}

// ----------------------------------------------------------------
// Function:	UpdatePixelEffect
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdatePixelEffect(const FStepInfo& StepInfo)
{
	// The pixel effect covers the area of the pattern borders, right of the row number gutter and below the channel headers
	const FCanvasRect Rect = GetPatternRect(GetUserInterface()->GetStyleSheet(), GetArranged().GetRect());
	const APatternLayout Layout = CalcLayout(Rect.GetWidth());
	const ivec2 AreaSize(FMax(0, Rect.GetWidth() - Layout.GetChannelX(0)), FMax(0, Rect.GetHeight() - Layout.m_HeaderHeight));
	const float32 DisplayScale = GetUserInterface()->GetDisplayScale();

	// A paused player keeps its last bars and levels, so the pixel effect is only fed while the audio runs
	if (!m_pAudioDriver->IsStarted())
	{
		m_PixelEffect.StopFeed();
	}
	else if (UsesPixelLevels())
	{
		// The smooth envelope is what the levels visualization shows, scaled to 0 - 255
		float32 aLevels[F_MOD_MAX_CHANNELS * 2];
		const int nChannels = FMin(m_ChannelVisInfo.GetNum(), F_MOD_MAX_CHANNELS);
		for (int iChannel = 0; iChannel < nChannels; iChannel++)
		{
			aLevels[iChannel * 2] = FClamp01(m_ChannelVisInfo[iChannel].m_aSmoothEnvelope[0] / 255.0f);
			aLevels[iChannel * 2 + 1] = FClamp01(m_ChannelVisInfo[iChannel].m_aSmoothEnvelope[1] / 255.0f);
		}

		const LBarLayout BarLayout = CalcBarLayout(Layout, DisplayScale);
		m_PixelEffect.FeedLevels(aLevels, nChannels, Layout.m_ColumnWidth + Layout.m_ChannelGap, BarLayout.m_LeftX, BarLayout.m_RightX, BarLayout.m_Width);
	}
	else if (m_pSpectrumAnalyzer != nullptr)
	{
		m_PixelEffect.FeedSpectrum(*m_pSpectrumAnalyzer);
	}
	else
	{
		m_PixelEffect.StopFeed();
	}

	m_PixelEffect.Update(StepInfo, AreaSize, DisplayScale, GetPixelMode());
}

// ----------------------------------------------------------------
// Function:	UpdateLevels
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdateLevels(float32 DeltaTime)
{
	const bool bPeak = m_Visualization == AVisualization::LEVELS_WITH_PEAK;
	const FTime Time = FPlatform::GetMonotonicTime();
	const int nChannels = m_ChannelVisInfo.GetNum();
	const float32 Blend = 1.0f - FMath::Exp2(-DeltaTime * 60.0f);

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		LChannelVisInfo& rVisInfo = m_ChannelVisInfo[iChannel];

		float32 aEnvelope[2] = {};
		if (ChannelInfo.m_bPlaying)
		{
			aEnvelope[0] = ChannelInfo.m_aOutput[0] * 255.0f;
			aEnvelope[1] = ChannelInfo.m_aOutput[1] * 255.0f;
		}

		rVisInfo.m_aSmoothEnvelope[0] += (aEnvelope[0] - rVisInfo.m_aSmoothEnvelope[0]) * Blend;
		rVisInfo.m_aSmoothEnvelope[1] += (aEnvelope[1] - rVisInfo.m_aSmoothEnvelope[1]) * Blend;

		if (bPeak)
		{
			for (int i = 0; i < 2; i++)
			{
				if (rVisInfo.m_aSmoothEnvelope[i] > rVisInfo.m_aPeak[i])
				{
					rVisInfo.m_aPeak[i] = rVisInfo.m_aSmoothEnvelope[i];
					rVisInfo.m_aPeakTime[i] = Time;
				}
				else if (rVisInfo.m_aPeak[i] > 0.0f)
				{
					rVisInfo.m_aPeak[i] -= PeakFalloff(Time, rVisInfo.m_aPeakTime[i]) * DeltaTime;
					rVisInfo.m_aPeak[i] = FMax(rVisInfo.m_aPeak[i], rVisInfo.m_aSmoothEnvelope[i]);
				}
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	UpdateSpectrumPeaks
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdateSpectrumPeaks(float32 DeltaTime)
{
	if (m_Visualization != AVisualization::SPECTRUM_WITH_PEAK || m_pSpectrumAnalyzer == nullptr)
		return;

	const int nBars = m_pSpectrumAnalyzer->GetNumBars();
	const FTime Time = FPlatform::GetMonotonicTime();

	if (m_SpectrumPeaks.GetNum() != nBars)
	{
		m_SpectrumPeaks.Clear();
		m_SpectrumPeaks.SetNum(nBars);
	}

	for (int iBar = 0; iBar < nBars; iBar++)
	{
		const float32 Magnitude = m_pSpectrumAnalyzer->GetBar(iBar);
		LSpectrumPeak& rPeak = m_SpectrumPeaks[iBar];

		if (Magnitude > rPeak.m_Peak)
		{
			rPeak.m_Peak = Magnitude;
			rPeak.m_PeakTime = Time;
		}
		else if (rPeak.m_Peak > 0.0f)
		{
			// The falloff is in the 0 to 255 units of the bars peak, so it falls at the same rate relative to the full height
			rPeak.m_Peak -= PeakFalloff(Time, rPeak.m_PeakTime) / 255.0f * DeltaTime;
			rPeak.m_Peak = FMax(rPeak.m_Peak, Magnitude);
		}
	}
}

// ----------------------------------------------------------------
// Function:	UpdateHighlight
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdateHighlight(const FDuration& DeltaTime)
{
	const FModuleState& State = m_FrameVis.m_State;
	if (State.GetLastRow() != m_iHighlightRow || State.GetPattern() != m_iHighlightPattern)
	{
		// A step to the next row slides on from where the highlight is and a jump or a new pattern moves it at once
		const bool bSlide = State.GetPattern() == m_iHighlightPattern && State.GetLastRow() == m_iHighlightRow + 1;
		m_HighlightFrom = bSlide ? GetHighlightPosition() : float32(State.GetLastRow());
		m_HighlightElapsed = FDuration();
		m_iHighlightPattern = State.GetPattern();
		m_iHighlightRow = State.GetLastRow();
	}

	// The row changed somewhere within the frame, so the slide has already begun
	m_HighlightElapsed += DeltaTime;
}

// ----------------------------------------------------------------
// Function:	GetHighlightPosition
// Description:	Eases out with the square of the remaining time
// ----------------------------------------------------------------
float32 APatternView::GetHighlightPosition() const
{
	const float32 Remaining = 1.0f - FClamp01(float32(m_HighlightElapsed.ToSecondsF64() / HIGHLIGHT_SLIDE_TIME.ToSecondsF64()));

	return float32(m_iHighlightRow) - (float32(m_iHighlightRow) - m_HighlightFrom) * Remaining * Remaining;
}

// ----------------------------------------------------------------
// Function:	StopSoloing
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::StopSoloing()
{
	if (m_pPlayer != nullptr)
	{
		for (int iChannel = m_ChannelVisInfo.GetNum(); iChannel--;)
			m_pPlayer->SetChannelMute(iChannel, false);
	}

	m_bSoloing = false;
}

// ----------------------------------------------------------------
// Function:	GetPatternRect
// Description:	Keeps the pattern inside the frame of a sliced background brush
// ----------------------------------------------------------------
FCanvasRect APatternView::GetPatternRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const
{
	const FHashKey BrushName = GetStyle(pStyleSheet).m_BrushName;
	if (BrushName.IsValidKey())
	{
		const FStyleBrush& Brush = pStyleSheet->FindBrush(BrushName);
		if (Brush.m_Type == FStyleBrush::TYPE_SLICE)
			return Rect - Brush.m_TextureMargin;
	}
	return Rect;
}

// ----------------------------------------------------------------
// Function:	CalcLayout
// Description:	N/A
// ----------------------------------------------------------------
APatternLayout APatternView::CalcLayout(int Width) const
{
	const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const int CharWidth = FMax(1, GetUserInterface()->GetTextProcessor()->Measure("0", pFont, 0).x);
	F_ASSERT(m_pInfo != nullptr);

	return APatternLayout::Calculate(Width, CharWidth, pFont->GetSize(), GetUserInterface()->GetDisplayScale(), m_ChannelVisInfo.GetNum(), m_PatternVis.GetInstrumentChars(), m_PatternVis.GetRowChars(), m_pInfo->m_bVolumeColumn);
}

// ----------------------------------------------------------------
// Function:	PaintChannelSeparators
// Description:	Covers channel gaps and adjacent cell borders
// ----------------------------------------------------------------
void APatternView::PaintChannelSeparators(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics) const
{
	const FString BrushName = GetWidgetProperties(pStyleSheet).ReturnPropertyValue<FString>("ChannelSeparatorBrush", "");
	if (BrushName.IsEmpty())
		return;

	const FStyleBrush& Brush = pStyleSheet->FindBrush(FHashKey(BrushName));
	const APatternLayout& Layout = Metrics.m_Layout;
	const int Width = Layout.m_ChannelGap + 2 * Layout.m_BorderWidth;
	if (Width <= 0)
		return;

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const int Left = Rect.GetLeft() + Layout.GetChannelX(iChannel) - Layout.m_ChannelGap - Layout.m_BorderWidth;
		if (Left >= Rect.GetRight())
			break;

		Brush.Paint(pCanvas, FCanvasRect(Left, Rect.GetTop(), Left + Width, Rect.GetBottom()));
	}
}

// ----------------------------------------------------------------
// Function:	PaintBorders
// Description:	Each channel and the gutter have their own quad with shared shader constants
// ----------------------------------------------------------------
void APatternView::PaintBorders(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	if (Metrics.m_Rows.m_iFirst == Metrics.m_Rows.m_iEnd)
		return;

	const APatternLayout& Layout = Metrics.m_Layout;
	m_BorderConstants.m_Grid = ivec4(Layout.m_GutterWidth, Layout.m_HeaderHeight, Layout.m_SeparatorInset, Layout.m_BorderWidth);
	m_BorderConstants.m_Rows = ivec4(Metrics.m_Rows.m_PatternY, Layout.m_RowStep, Layout.m_RowHeight, m_PatternVis.GetNumRows());
	m_BorderConstants.m_Groups = ivec4(APatternLayout::ROWS_PER_GROUP, Layout.m_GroupPitch, 0, 0);
	for (int i = 0; i < int(APatternField::COUNT); i++)
	{
		m_BorderConstants.m_FieldEnds[i] = Layout.m_aFields[FMin(i, Layout.m_nFields - 1)].m_Right;
	}
	m_BorderConstants.m_BorderShade = FColorTransfer::ToLinear(Colors.Border).ToVec4();
	m_BorderConstants.m_FillShade = FColorTransfer::ToLinear(Colors.Fill).ToVec4();

	for (int iChannel = -1; iChannel < nChannels; iChannel++)
	{
		FCanvasRect ChannelRect = iChannel < 0 ? GetGutterRect(Rect, Metrics) : GetChannelRect(Rect, Metrics, iChannel);
		if (ChannelRect.GetLeft() >= Rect.GetRight())
			break;
		ChannelRect.SetRight(FMin(ChannelRect.GetRight(), Rect.GetRight()));
		ChannelRect.TranslateTop(Layout.m_HeaderHeight);

		// Each channel uses the same local coordinates, with the gutter preceding the channel fields
		const int TextureLeft = iChannel < 0 ? 0 : m_BorderConstants.m_Grid.x;
		const FCanvasRect TextureRect(TextureLeft, Layout.m_HeaderHeight, TextureLeft + ChannelRect.GetWidth(), Rect.GetHeight());
		pCanvas->PaintCustom(ChannelRect, TextureRect, &m_BorderAttrib, F_COLOR_WHITE);
	}
}

// ----------------------------------------------------------------
// Function:	PaintVisualization
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintVisualization(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	if (m_Visualization == AVisualization::OFF || UsesSpectrum() || UsesPixelEffect())
		return;

	const LBarLayout BarLayout = CalcBarLayout(Metrics.m_Layout, Metrics.m_DisplayScale);
	const int Inset = BarLayout.m_Inset;
	const int BarPatternWidth = BarLayout.m_PatternWidth;
	const int BarWidth = BarLayout.m_Width;
	const int LeftBarX = BarLayout.m_LeftX;
	const int RightBarX = BarLayout.m_RightX;

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const FCanvasRect ChannelRect = GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		const LChannelVisInfo& rVisInfo = m_ChannelVisInfo[iChannel];
		const int aEnvelope[2] = { FMath::RoundToInt32(rVisInfo.m_aSmoothEnvelope[0]), FMath::RoundToInt32(rVisInfo.m_aSmoothEnvelope[1]) };

		F_ASSERT(ChannelInfo.m_NoteAge >= 0);
		const float32 ColorBlend = ChannelInfo.m_NoteAge / (ChannelInfo.m_NoteAge + 16.0f);
		const FColor32 ColorVisualization = FColorTransfer::ToSRGB8(FMath::Lerp(Colors.VisualizationHiLinear, Colors.VisualizationLoLinear, ColorBlend));

		if (m_Visualization == AVisualization::LEVELS || m_Visualization == AVisualization::LEVELS_WITH_PEAK)
		{
			if (aEnvelope[0] > 0)
			{
				FCanvasRect TextureRect(0, aEnvelope[0], BarPatternWidth, 0);
				FCanvasRect ScreenRect(0, 0, BarWidth, ScaleToDisplay(aEnvelope[0], Metrics.m_DisplayScale));
				ScreenRect.Align(ChannelRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
				ScreenRect.Translate(LeftBarX, 0);
				pCanvas->PaintCustom(ScreenRect, TextureRect, &m_Attrib, ColorVisualization);
			}
			if (aEnvelope[1] > 0)
			{
				FCanvasRect TextureRect(0, aEnvelope[1], BarPatternWidth, 0);
				FCanvasRect ScreenRect(0, 0, BarWidth, ScaleToDisplay(aEnvelope[1], Metrics.m_DisplayScale));
				ScreenRect.Align(ChannelRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
				ScreenRect.Translate(RightBarX, 0);
				pCanvas->PaintCustom(ScreenRect, TextureRect, &m_Attrib, ColorVisualization);
			}
		}

		if (m_Visualization == AVisualization::LEVELS_WITH_PEAK)
		{
			for (int i = 0; i < 2; i++)
			{
				const int Peak = FMath::RoundToInt32(rVisInfo.m_aPeak[i]);
				if (Peak > 0)
				{
					const int PeakHeight = ScaleToDisplay(Peak, Metrics.m_DisplayScale);
					const int y = ChannelRect.GetBottom() - PeakHeight - Inset;
					if (i == 0)
						pCanvas->PaintLine(ivec2(ChannelRect.GetLeft() + LeftBarX, y), ivec2(ChannelRect.GetLeft() + LeftBarX + BarWidth, y), Colors.VisualizationHi);
					else
						pCanvas->PaintLine(ivec2(ChannelRect.GetLeft() + RightBarX, y), ivec2(ChannelRect.GetLeft() + RightBarX + BarWidth, y), Colors.VisualizationHi);
				}
			}
		}

		if (m_Visualization == AVisualization::STRIPE)
		{
			const int HalfWidth = ChannelRect.GetWidth() >> 1;

			if (aEnvelope[0] > 0)
			{
				FCanvasRect RectL = ChannelRect;
				RectL.TranslateRight(-HalfWidth - Inset);
				pCanvas->PaintRect(RectL, FColor32(ColorVisualization, uint8(aEnvelope[0])));
			}
			if (aEnvelope[1] > 0)
			{
				FCanvasRect RectR = ChannelRect;
				RectR.TranslateLeft(HalfWidth + Inset);
				pCanvas->PaintRect(RectR, FColor32(ColorVisualization, uint8(aEnvelope[1])));
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	PaintSpectrum
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintSpectrum(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics, const LColors& Colors) const
{
	const bool bPeak = m_Visualization == AVisualization::SPECTRUM_WITH_PEAK;
	if ((m_Visualization != AVisualization::SPECTRUM && !bPeak) || m_pSpectrumAnalyzer == nullptr)
		return;

	FCanvasRect SpectrumRect = Rect;
	SpectrumRect.TranslateLeft(Metrics.m_Layout.GetChannelX(0));

	const int nBars = m_pSpectrumAnalyzer->GetNumBars();
	const int TotalWidth = SpectrumRect.GetWidth();
	const int AreaHeight = SpectrumRect.GetHeight();
	const int Inset = ScaleToDisplay(1, Metrics.m_DisplayScale);
	const bool bDrawPeak = bPeak && m_SpectrumPeaks.GetNum() == nBars;

	for (int iBar = 0; iBar < nBars; iBar++)
	{
		const float32 Magnitude = m_pSpectrumAnalyzer->GetBar(iBar);
		const int BarHeight = FMath::RoundToInt32(Magnitude * float32(AreaHeight));
		const int BarLeft = SpectrumRect.GetLeft() + iBar * TotalWidth / nBars;
		const int BarRight = SpectrumRect.GetLeft() + (iBar + 1) * TotalWidth / nBars - 1;

		if (BarHeight > 0)
		{
			// Texture coordinates stay unscaled so the shader dot pattern keeps its apparent size
			const int PatternHeight = UnscaleFromDisplay(BarHeight, Metrics.m_DisplayScale);
			const int PatternWidth = UnscaleFromDisplay(BarRight - BarLeft, Metrics.m_DisplayScale);

			const FCanvasRect TextureRect(0, PatternHeight, PatternWidth, 0);
			const FCanvasRect ScreenRect(BarLeft, SpectrumRect.GetBottom() - BarHeight, BarRight, SpectrumRect.GetBottom());

			const float32 ColorBlend = FClamp01(Magnitude * 8.0f);
			const FColor32 BarColor = FColorTransfer::ToSRGB8(FMath::Lerp(Colors.VisualizationLoLinear, Colors.VisualizationHiLinear, ColorBlend));

			pCanvas->PaintCustom(ScreenRect, TextureRect, &m_SpectrumAttrib, BarColor);
		}

		if (bDrawPeak)
		{
			const int PeakHeight = FMath::RoundToInt32(m_SpectrumPeaks[iBar].m_Peak * float32(AreaHeight));
			if (PeakHeight > 0)
			{
				const int y = SpectrumRect.GetBottom() - PeakHeight - Inset;
				pCanvas->PaintLine(ivec2(BarLeft, y), ivec2(BarRight, y), Colors.VisualizationHi);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	PaintPixelEffect
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintPixelEffect(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics) const
{
	if (!UsesPixelEffect())
		return;

	FCanvasRect EffectRect = Rect;
	EffectRect.TranslateLeft(Metrics.m_Layout.GetChannelX(0));
	EffectRect.TranslateTop(Metrics.m_Layout.m_HeaderHeight);
	m_PixelEffect.Paint(pCanvas, EffectRect);
}

// ----------------------------------------------------------------
// Function:	PaintHighlight
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintHighlight(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const LMetrics& Metrics) const
{
	const APatternLayout& Layout = Metrics.m_Layout;
	const APatternRows& Rows = Metrics.m_Rows;
	if (Rows.m_iFirst == Rows.m_iEnd || State.GetLastRow() != m_iHighlightRow)
		return;

	FCanvasRect BodyRect = Rect;
	BodyRect.TranslateTop(Layout.m_HeaderHeight);
	pCanvas->PushViewport(BodyRect);

	const float32 Position = GetHighlightPosition();
	const int iRow = int(Position);
	const int RowY = Layout.GetRowY(iRow) + FMath::RoundToInt32(float32(Layout.GetRowY(iRow + 1) - Layout.GetRowY(iRow)) * (Position - float32(iRow)));

	// The highlight spans the gutter and every channel that is in view
	const int y = Rect.GetTop() + Rows.m_PatternY + RowY;
	const int Right = FMin(Rect.GetLeft() + Layout.GetChannelX(nChannels - 1) + Layout.m_ColumnWidth, Rect.GetRight());
	pStyleSheet->PaintBrush(pCanvas, "Highlight", FCanvasRect(Rect.GetLeft(), y, Right, y + Layout.m_RowHeight));

	pCanvas->PopViewport();
}

// ----------------------------------------------------------------
// Function:	PaintText
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintText(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const FFont* pFont, int TextStyle, const LMetrics& Metrics, const LColors& Colors) const
{
	const APatternLayout& Layout = Metrics.m_Layout;
	const APatternRows& Rows = Metrics.m_Rows;
	if (Rows.m_iFirst == Rows.m_iEnd)
		return;

	const FPropertyMapHashKey& Properties = GetWidgetProperties(pStyleSheet);
	const float32 NonNoteOpacity = FClamp01(Properties.ReturnPropertyValue<float32>("NonNoteOpacity", 0.5f));
	const float32 EmptyFieldOpacity = FClamp01(Properties.ReturnPropertyValue<float32>("EmptyFieldOpacity", 0.25f));

	FCanvasRect BodyRect = Rect;
	BodyRect.TranslateTop(Layout.m_HeaderHeight);
	pCanvas->PushViewport(BodyRect);

	for (int iChannel = -1; iChannel < nChannels; iChannel++)
	{
		const FCanvasRect ChannelRect = iChannel < 0 ? GetGutterRect(Rect, Metrics) : GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		const bool bMuted = iChannel >= 0 && m_FrameVis.m_aChannels[iChannel].m_bMuted;
		for (int iRow = Rows.m_iFirst; iRow < Rows.m_iEnd; iRow++)
		{
			const int y = Rect.GetTop() + Rows.m_PatternY + Layout.GetRowY(iRow);
			FColor32 Color = (iRow & 7) ? Colors.PatternNotePlayed : Colors.PatternNotePlayedLight;
			if (iRow == State.GetLastRow())
				Color = Colors.PatternNoteCurrent;
			else if (iRow > State.GetLastRow())
				Color = (iRow & 7) ? Colors.PatternNoteNext : Colors.PatternNoteNextLight;
			if (bMuted)
				Color = Colors.ChannelMuted;

			if (iChannel < 0)
			{
				const FCanvasRect TextRect(ChannelRect.GetLeft(), y, ChannelRect.GetRight(), y + Layout.m_RowHeight);
				pCanvas->PaintText(TextRect, m_PatternVis.GetRowText(iRow), pFont, Color, TextStyle);
				continue;
			}

			const int iCell = iRow * nChannels + iChannel;
			for (int iField = 0; iField < Layout.m_nFields; iField++)
			{
				const APatternLayout::LField& Field = Layout.m_aFields[iField];
				FColor32 FieldColor = Color;
				const float32 Opacity = (Field.m_Field == APatternField::NOTE ? 1.0f : NonNoteOpacity) * (m_PatternVis.HasText(iCell, Field.m_Field) ? 1.0f : EmptyFieldOpacity);
				FieldColor.SetAlphaI8(uint8(float32(FieldColor.GetAlphaI8()) * Opacity));
				const FCanvasRect TextRect(ChannelRect.GetLeft() + Field.m_Left, y, ChannelRect.GetLeft() + Field.m_Right, y + Layout.m_RowHeight);
				pCanvas->PaintText(TextRect, m_PatternVis.GetText(iCell, Field.m_Field), pFont, FieldColor, TextStyle);
			}
		}
	}

	pCanvas->PopViewport();
}

// ----------------------------------------------------------------
// Function:	PaintHeaders
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintHeaders(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const FFont* pFont, int TextStyle, const LMetrics& Metrics, const LColors& Colors) const
{
	const FModuleSong* pSong = m_pPlayer->GetSong();
	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		FCanvasRect HeaderRect = GetChannelRect(Rect, Metrics, iChannel);
		if (!HeaderRect.Overlaps(Rect))
			break;

		HeaderRect.SetBottom(FMin(HeaderRect.GetBottom(), HeaderRect.GetTop() + Metrics.m_Layout.m_HeaderHeight));

		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		const bool bActive = ChannelInfo.m_bPlaying && (ChannelInfo.m_aOutput[0] > 0 || ChannelInfo.m_aOutput[1] > 0);
		const FColor32& Color = ChannelInfo.m_bMuted ? Colors.ChannelMuted : bActive ? Colors.ChannelOn : Colors.ChannelOff;
		const char aChannelText[] = { ChannelInfo.m_bMuted ? 'X' : char('0' + iChannel / 10), ChannelInfo.m_bMuted ? 'X' : char('0' + iChannel % 10), 0 };
		const char aAdlibChannelText[] = { aChannelText[0], aChannelText[1], '\xE2', '\x99', '\xAA', 0 };

		pCanvas->PaintText(HeaderRect, pSong->GetAdlibChannel(iChannel) >= 0 ? aAdlibChannelText : aChannelText, pFont, Color, TextStyle);
	}
}

// ----------------------------------------------------------------
// Function:	CalcBarLayout
// Description:	N/A
// ----------------------------------------------------------------
APatternView::LBarLayout APatternView::CalcBarLayout(const APatternLayout& Layout, float32 DisplayScale)
{
	LBarLayout BarLayout;
	BarLayout.m_Inset = ScaleToDisplay(1, DisplayScale);
	BarLayout.m_PatternWidth = FMax(3, UnscaleFromDisplay((Layout.m_ColumnWidth - 3 * BarLayout.m_Inset) / 2, DisplayScale) / 3 * 3);
	BarLayout.m_Width = ScaleToDisplay(BarLayout.m_PatternWidth, DisplayScale);
	BarLayout.m_LeftX = (Layout.m_ColumnWidth - 2 * BarLayout.m_Width - BarLayout.m_Inset) / 2;
	BarLayout.m_RightX = BarLayout.m_LeftX + BarLayout.m_Width + BarLayout.m_Inset;

	return BarLayout;
}

// ----------------------------------------------------------------
// Function:	GetGutterRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect APatternView::GetGutterRect(const FCanvasRect& Rect, const LMetrics& Metrics)
{
	FCanvasRect GutterRect = FCanvasRect::SizeConstruct(Metrics.m_Layout.m_GutterWidth, Rect.GetHeight());
	GutterRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);

	return GutterRect;
}

// ----------------------------------------------------------------
// Function:	GetChannelRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect APatternView::GetChannelRect(const FCanvasRect& Rect, const LMetrics& Metrics, int iChannel)
{
	F_ASSERT(iChannel >= 0);

	FCanvasRect ChannelRect = FCanvasRect::SizeConstruct(Metrics.m_Layout.m_ColumnWidth, Rect.GetHeight());
	ChannelRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
	ChannelRect.Translate(Metrics.m_Layout.GetChannelX(iChannel), 0);

	return ChannelRect;
}
