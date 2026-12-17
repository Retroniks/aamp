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
#include <framework/audio/base/audioutil.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/audio/dsp/dsp_spectrumanalyzer.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/base/types/color.h>
#include "patternview.h"

F_CLASS_REGISTER(APatternView);

constexpr FDuration HIGHLIGHT_SLIDE_TIME = FDuration::FromMillisecondsI64(32);	// Time highlight takes to slide to the next row
constexpr float32 SPECTRUM_COLOR_SCALE = 3.5f;									// Spectrum color blend amplification
constexpr float32 AMPLITUDE_EXPONENT = 0.6f;									// Remaps amplitude to match perceived loudness
constexpr float32 LEVELS_SCALE = 1.41421356f;									// Peak to RMS of a sine to match levels with spectrum
constexpr int VISBAR_HEIGHT = 256;												// Full bar height in unscaled pixels

// ----------------------------------------------------------------
// Function:	ToLoudness
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE static float32 ToLoudness(float32 Amplitude)
{
	return FMath::Pow(Amplitude, AMPLITUDE_EXPONENT);
}

// ----------------------------------------------------------------
// Function:	CalculateBarHeight
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE static int CalculateBarHeight(float32 Value, int ContentHeight, int DisplayScale)
{
	const int FullHeight = FMin(VISBAR_HEIGHT, ContentHeight / DisplayScale);
	return FMath::RoundToInt32(Value * float32(FullHeight));
}

// ----------------------------------------------------------------
// Function:	PeakFalloff
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE static float32 PeakFalloff(const FTime& Time, const FTime& PeakTime)
{
	const float64 f = FMax(0.0, (Time - PeakTime).ToSecondsF64() - 0.5);
	return float32(60.0 / 255.0 * f*f*f*f);
}

// ----------------------------------------------------------------
// Function:	PaintBar
// Description:	N/A
// ----------------------------------------------------------------
static void PaintBar(FCanvas* pCanvas, int Left, int Right, int Bottom, int Height, int DisplayScale, const FGpuGraphicsAttrib* pAttrib, const FColor32& Color)
{
	const FCanvasRect TextureRect(0, Height, (Right - Left) / DisplayScale, 0);
	const FCanvasRect ScreenRect(Left, Bottom - Height * DisplayScale, Right, Bottom);
	pCanvas->PaintCustom(ScreenRect, TextureRect, pAttrib, Color);
}

// ----------------------------------------------------------------
// Function:	PaintPeak
// Description:	N/A
// ----------------------------------------------------------------
static void PaintPeak(FCanvas* pCanvas, int Left, int Right, int Bottom, int Height, int DisplayScale, const FColor32& Color)
{
	const int Top = Bottom - (Height + 1) * DisplayScale;
	pCanvas->PaintRect(FCanvasRect(Left, Top, Right, Top + DisplayScale), Color);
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
		m_ChannelLevels.SetNum(pPlayer->GetNumChannels());
	else
		m_ChannelLevels.Clear();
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
	m_ChannelLevels.Clear();
}

// ----------------------------------------------------------------
// Function:	UpdatePlayerState
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdatePlayerState(const FStepInfo& StepInfo)
{
	const bool bWasPlaying = m_bPlaying;
	const float32 DeltaTime = StepInfo.GetDeltaTime32();

	// Pixel effect is freed here rather than when mode changes, since a paint earlier in the frame may still refer to it
	if (!IsPixelEffectsActive() && m_PixelEffects.IsAllocated())
		m_PixelEffects.Release();

	m_bPlaying = false;

	if (m_pPlayer && m_pPlayer->IsPlaying())
	{
		const auto SampleClock = m_pAudioDriver->GetMixer().GetSampleClock();

		m_bPlaying = m_pPlayer->UpdateVisualization(SampleClock, m_FrameVis);

		if (m_bPlaying)
		{
			m_PatternVis.Update(m_pPlayer->GetSong(), m_FrameVis.m_State);
			UpdateHighlight(StepInfo.GetDeltaTime());

			if (IsLevelsActive())
				UpdateLevels(DeltaTime);

			if (m_pSpectrumAnalyzer && IsSpectrumActive())
			{
				m_pSpectrumAnalyzer->Compute();
				UpdateSpectrumPeaks(DeltaTime);
			}

			if (IsPixelEffectsActive())
				UpdatePixelEffects(StepInfo);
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

	if (m_pSpectrumAnalyzer != nullptr)
	{
		const bool bSpectrumActive = IsSpectrumActive();
		if (bSpectrumActive && !m_pSpectrumAnalyzer->IsEnabled())
			m_pSpectrumAnalyzer->Restart();

		m_pSpectrumAnalyzer->SetEnabled(bSpectrumActive);
	}
}

// ----------------------------------------------------------------
// Function:	ReleaseGpuResources
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::ReleaseGpuResources()
{
	m_PixelEffects.Release();
}

// ----------------------------------------------------------------
// Function:	RenderOffscreen
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::RenderOffscreen(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad)
{
	if (IsPixelEffectsActive())
		m_PixelEffects.Render(pRC, iPass, pUnitQuad);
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
	const int nChannels = m_ChannelLevels.GetNum();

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
	PaintLevels(pCanvas, InnerRect, nChannels, Metrics, Colors);
	PaintSpectrum(pCanvas, InnerRect, Metrics, Colors);
	PaintPixelEffects(pCanvas, InnerRect, Metrics);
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

		if (iSoloChannel >= 0 && iSoloChannel < m_ChannelLevels.GetNum())
		{
			for (int iChannel = m_ChannelLevels.GetNum(); iChannel--;)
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
// Function:	StopSoloing
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::StopSoloing()
{
	if (m_pPlayer != nullptr)
	{
		for (int iChannel = m_ChannelLevels.GetNum(); iChannel--;)
			m_pPlayer->SetChannelMute(iChannel, false);
	}

	m_bSoloing = false;
}

// ----------------------------------------------------------------
// Function:	IsSpectrumActive
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::IsSpectrumActive() const
{
	return m_Visualization == AVisualization::SPECTRUM || m_Visualization == AVisualization::SPECTRUM_WITH_PEAK || m_Visualization == AVisualization::FIRE_SPECTRUM || m_Visualization == AVisualization::WATERFALL_SPECTRUM;
}

// ----------------------------------------------------------------
// Function:	IsLevelsActive
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::IsLevelsActive() const
{
	return m_Visualization == AVisualization::LEVELS || m_Visualization == AVisualization::LEVELS_WITH_PEAK || m_Visualization == AVisualization::STRIPE || m_Visualization == AVisualization::FIRE_LEVELS || m_Visualization == AVisualization::WATERFALL_LEVELS;
}

// ----------------------------------------------------------------
// Function:	IsPixelEffectsActive
// Description:	N/A
// ----------------------------------------------------------------
bool APatternView::IsPixelEffectsActive() const
{
	return m_Visualization == AVisualization::FIRE_LEVELS || m_Visualization == AVisualization::FIRE_SPECTRUM || m_Visualization == AVisualization::WATERFALL_LEVELS || m_Visualization == AVisualization::WATERFALL_SPECTRUM;
}

// ----------------------------------------------------------------
// Function:	UpdatePixelEffects
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdatePixelEffects(const FStepInfo& StepInfo)
{
	const FCanvasRect Rect = GetPatternRect(GetUserInterface()->GetStyleSheet(), GetArranged().GetRect());
	const APatternLayout Layout = CalcLayout(Rect.GetWidth());
	const ivec2 ContentSize(FMax(0, Rect.GetWidth() - Layout.GetChannelX(0)), FMax(0, Rect.GetHeight() - Layout.m_HeaderHeight));
	const int DisplayScale = GetUserInterface()->GetDisplayScale();

	float32 aLoudness[APixelEffects::MAX_MAGNITUDES];

	if (!m_pAudioDriver->IsStarted())
	{
		m_PixelEffects.StopFeed();
	}
	else if (IsLevelsActive())
	{
		F_ASSERT_STATIC(F_MOD_MAX_CHANNELS * 2 <= APixelEffects::MAX_MAGNITUDES);

		const int nChannels = m_ChannelLevels.GetNum();
		const int nBars = nChannels * 2;
		const float32 LevelCompensationGain = GetLevelCompensationGain();

		for (int iChannel = 0; iChannel < nChannels; iChannel++)
		{
			aLoudness[iChannel * 2] = ToLoudness(m_ChannelLevels[iChannel].m_aSmoothEnvelope[0] * LevelCompensationGain);
			aLoudness[iChannel * 2 + 1] = ToLoudness(m_ChannelLevels[iChannel].m_aSmoothEnvelope[1] * LevelCompensationGain);
		}

		const LBarLayout BarLayout = CalcBarLayout(Layout, DisplayScale);
		m_PixelEffects.FeedLevels(FArrayView<const float32>(aLoudness, nBars), Layout.m_ColumnWidth + Layout.m_ChannelGap, BarLayout.m_LeftX, BarLayout.m_RightX, BarLayout.m_Width);
	}
	else if (m_pSpectrumAnalyzer != nullptr)
	{
		F_ASSERT(m_pSpectrumAnalyzer->GetNumBars() <= APixelEffects::MAX_MAGNITUDES);

		const int nBars = FMin(m_pSpectrumAnalyzer->GetNumBars(), APixelEffects::MAX_MAGNITUDES);
		for (int i = 0; i < nBars; i++)
			aLoudness[i] = ToLoudness(m_pSpectrumAnalyzer->GetBar(i));

		m_PixelEffects.FeedSpectrum(FArrayView<const float32>(aLoudness, nBars));
	}
	else
	{
		m_PixelEffects.StopFeed();
	}

	const APixelEffects::LMode Mode = m_Visualization == AVisualization::WATERFALL_LEVELS || m_Visualization == AVisualization::WATERFALL_SPECTRUM ? APixelEffects::LMode::WATERFALL : APixelEffects::LMode::FIRE;
	m_PixelEffects.Update(StepInfo, ContentSize, DisplayScale, Mode);
}

// ----------------------------------------------------------------
// Function:	UpdateLevels
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::UpdateLevels(float32 DeltaTime)
{
	const bool bPeak = m_Visualization == AVisualization::LEVELS_WITH_PEAK;
	const FTime Time = FPlatform::GetMonotonicTime();
	const int nChannels = m_ChannelLevels.GetNum();
	const float32 Blend = 1.0f - FMath::Exp2(-DeltaTime * 60.0f);
	const float32 LevelCompensationGain = GetLevelCompensationGain();

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		LChannelLevels& rLevels = m_ChannelLevels[iChannel];

		float32 aEnvelope[2] = {};
		if (ChannelInfo.m_bPlaying)
		{
			aEnvelope[0] = ChannelInfo.m_aOutput[0];
			aEnvelope[1] = ChannelInfo.m_aOutput[1];
		}

		rLevels.m_aSmoothEnvelope[0] += (aEnvelope[0] - rLevels.m_aSmoothEnvelope[0]) * Blend;
		rLevels.m_aSmoothEnvelope[1] += (aEnvelope[1] - rLevels.m_aSmoothEnvelope[1]) * Blend;

		if (bPeak)
		{
			for (int i = 0; i < 2; i++)
			{
				const float32 Loudness = ToLoudness(rLevels.m_aSmoothEnvelope[i] * LevelCompensationGain);
				if (Loudness > rLevels.m_aPeak[i])
				{
					rLevels.m_aPeak[i] = Loudness;
					rLevels.m_aPeakTime[i] = Time;
				}
				else if (rLevels.m_aPeak[i] > 0.0f)
				{
					rLevels.m_aPeak[i] -= PeakFalloff(Time, rLevels.m_aPeakTime[i]) * DeltaTime;
					rLevels.m_aPeak[i] = FMax(rLevels.m_aPeak[i], Loudness);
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
		const float32 Loudness = ToLoudness(m_pSpectrumAnalyzer->GetBar(iBar));
		LSpectrumPeak& rPeak = m_SpectrumPeaks[iBar];

		if (Loudness > rPeak.m_Peak)
		{
			rPeak.m_Peak = Loudness;
			rPeak.m_PeakTime = Time;
		}
		else if (rPeak.m_Peak > 0.0f)
		{
			rPeak.m_Peak -= PeakFalloff(Time, rPeak.m_PeakTime) * DeltaTime;
			rPeak.m_Peak = FMax(rPeak.m_Peak, Loudness);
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
		const bool bSlide = State.GetPattern() == m_iHighlightPattern && State.GetLastRow() == m_iHighlightRow + 1;
		m_HighlightFrom = bSlide ? GetHighlightPosition() : float32(State.GetLastRow());
		m_HighlightElapsed = FDuration();
		m_iHighlightPattern = State.GetPattern();
		m_iHighlightRow = State.GetLastRow();
	}

	m_HighlightElapsed += DeltaTime;
}

// ----------------------------------------------------------------
// Function:	GetHighlightPosition
// Description:	N/A
// ----------------------------------------------------------------
float32 APatternView::GetHighlightPosition() const
{
	const float32 Remaining = 1.0f - FClamp01(float32(m_HighlightElapsed.ToSecondsF64() / HIGHLIGHT_SLIDE_TIME.ToSecondsF64()));
	return float32(m_iHighlightRow) - (float32(m_iHighlightRow) - m_HighlightFrom) * Remaining * Remaining;
}

// ----------------------------------------------------------------
// Function:	GetLevelCompensationGain
// Description:	N/A
// ----------------------------------------------------------------
float32 APatternView::GetLevelCompensationGain() const
{
	F_ASSERT(m_pPlayer != nullptr);
	return LEVELS_SCALE * FAudioUtil::ConvertdB2Linear(m_pPlayer->GetVolumeDB());
}

// ----------------------------------------------------------------
// Function:	GetPatternRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect APatternView::GetPatternRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const
{
	const FHashKey BrushName = GetStyle(pStyleSheet).m_BrushName;
	if (BrushName.IsValidKey())
	{
		const FStyleBrush& Brush = pStyleSheet->FindBrush(BrushName);
		if (Brush.m_Type == FStyleBrush::TYPE_SLICE)
			return Rect - Brush.m_BitmapBorder;
	}
	return Rect;
}

// ----------------------------------------------------------------
// Function:	CalcLayout
// Description:	N/A
// ----------------------------------------------------------------
APatternLayout APatternView::CalcLayout(int Width) const
{
	F_ASSERT(m_pInfo != nullptr);

	const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const int CharWidth = FMax(1, GetUserInterface()->GetTextProcessor()->Measure("0", pFont, 0).x);

	return APatternLayout::Calculate(Width, CharWidth, pFont->GetSize(), GetUserInterface()->GetDisplayScale(), m_ChannelLevels.GetNum(), m_PatternVis.GetInstrumentChars(), m_PatternVis.GetRowChars(), m_pInfo->m_bVolumeColumn);
}

// ----------------------------------------------------------------
// Function:	PaintChannelSeparators
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintBorders(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	if (Metrics.m_Rows.m_iFirst == Metrics.m_Rows.m_iEnd)
		return;

	const APatternLayout& Layout = Metrics.m_Layout;
	m_BorderConstants.m_Grid = ivec4(Layout.m_GutterWidth, Layout.m_HeaderHeight, Layout.m_SeparatorInset, Layout.m_BorderWidth);
	m_BorderConstants.m_Rows = ivec4(Metrics.m_Rows.m_PatternY, Layout.m_RowStep, Layout.m_RowHeight, m_PatternVis.GetNumRows());
	m_BorderConstants.m_Groups = ivec4(APatternLayout::ROWS_PER_GROUP, Layout.m_GroupPitch, 0, 0);
	m_BorderConstants.m_BorderShade = FColorTransfer::ToLinear(Colors.Border).ToVec4();
	m_BorderConstants.m_FillShade = FColorTransfer::ToLinear(Colors.Fill).ToVec4();

	for (int i = 0; i < int(APatternField::COUNT); i++)
		m_BorderConstants.m_FieldEnds[i] = Layout.m_aFields[FMin(i, Layout.m_nFields - 1)].m_Right;

	for (int iChannel = -1; iChannel < nChannels; iChannel++)
	{
		FCanvasRect ChannelRect = iChannel < 0 ? GetGutterRect(Rect, Metrics) : GetChannelRect(Rect, Metrics, iChannel);
		if (ChannelRect.GetLeft() >= Rect.GetRight())
			break;

		ChannelRect.SetRight(FMin(ChannelRect.GetRight(), Rect.GetRight()));
		ChannelRect.TranslateTop(Layout.m_HeaderHeight);

		const int TextureLeft = iChannel < 0 ? 0 : m_BorderConstants.m_Grid.x;
		const FCanvasRect TextureRect(TextureLeft, Layout.m_HeaderHeight, TextureLeft + ChannelRect.GetWidth(), Rect.GetHeight());
		pCanvas->PaintCustom(ChannelRect, TextureRect, &m_BorderAttrib, F_COLOR_WHITE);
	}
}

// ----------------------------------------------------------------
// Function:	PaintLevels
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintLevels(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	if (m_Visualization == AVisualization::OFF || IsSpectrumActive() || IsPixelEffectsActive())
		return;

	const int DisplayScale = Metrics.m_DisplayScale;
	const LBarLayout BarLayout = CalcBarLayout(Metrics.m_Layout, DisplayScale);
	const float32 LevelCompensationGain = GetLevelCompensationGain();

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const FCanvasRect ChannelRect = GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		const LChannelLevels& rLevels = m_ChannelLevels[iChannel];
		const int aBarLeft[2] = { ChannelRect.GetLeft() + BarLayout.m_LeftX, ChannelRect.GetLeft() + BarLayout.m_RightX };
		const int Bottom = ChannelRect.GetBottom();

		F_ASSERT(ChannelInfo.m_NoteAge >= 0);
		const float32 ColorBlend = ChannelInfo.m_NoteAge / (ChannelInfo.m_NoteAge + 16.0f);
		const FColor32 ColorVisualization = FColorTransfer::ToSRGB8(FMath::Lerp(Colors.VisualizationHiLinear, Colors.VisualizationLoLinear, ColorBlend));

		if (m_Visualization == AVisualization::LEVELS || m_Visualization == AVisualization::LEVELS_WITH_PEAK)
		{
			for (int i = 0; i < 2; i++)
			{
				const int BarHeight = CalculateBarHeight(ToLoudness(rLevels.m_aSmoothEnvelope[i] * LevelCompensationGain), ChannelRect.GetHeight(), DisplayScale);
				if (BarHeight > 0)
					PaintBar(pCanvas, aBarLeft[i], aBarLeft[i] + BarLayout.m_Width, Bottom, BarHeight, DisplayScale, &m_Attrib, ColorVisualization);
			}
		}

		if (m_Visualization == AVisualization::LEVELS_WITH_PEAK)
		{
			for (int i = 0; i < 2; i++)
			{
				const int PeakHeight = CalculateBarHeight(rLevels.m_aPeak[i], ChannelRect.GetHeight(), DisplayScale);
				if (PeakHeight > 0)
					PaintPeak(pCanvas, aBarLeft[i], aBarLeft[i] + BarLayout.m_Width, Bottom, PeakHeight, DisplayScale, Colors.VisualizationHi);
			}
		}

		if (m_Visualization == AVisualization::STRIPE)
		{
			const int HalfWidth = ChannelRect.GetWidth() >> 1;
			const int Inset = DisplayScale;
			const uint8 aAlpha[2] = {
				F_COLOR_F2I(FClamp01(ToLoudness(rLevels.m_aSmoothEnvelope[0] * LevelCompensationGain))),
				F_COLOR_F2I(FClamp01(ToLoudness(rLevels.m_aSmoothEnvelope[1] * LevelCompensationGain)))
			};

			if (aAlpha[0] > 0)
			{
				FCanvasRect RectL = ChannelRect;
				RectL.TranslateRight(-HalfWidth - Inset);
				pCanvas->PaintRect(RectL, FColor32(ColorVisualization, aAlpha[0]));
			}
			if (aAlpha[1] > 0)
			{
				FCanvasRect RectR = ChannelRect;
				RectR.TranslateLeft(HalfWidth + Inset);
				pCanvas->PaintRect(RectR, FColor32(ColorVisualization, aAlpha[1]));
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

	FCanvasRect ContentRect = Rect;
	ContentRect.TranslateLeft(Metrics.m_Layout.GetChannelX(0));

	const int DisplayScale = Metrics.m_DisplayScale;
	const int nBars = m_pSpectrumAnalyzer->GetNumBars();
	const int ContentWidth = ContentRect.GetWidth();
	const int ContentHeight = ContentRect.GetHeight();
	const int Bottom = ContentRect.GetBottom();
	const bool bDrawPeak = bPeak && m_SpectrumPeaks.GetNum() == nBars;

	for (int iBar = 0; iBar < nBars; iBar++)
	{
		// Bars are separated by one unscaled pixel
		const int BarLeft = ContentRect.GetLeft() + iBar * ContentWidth / nBars;
		const int BarRight = ContentRect.GetLeft() + (iBar + 1) * ContentWidth / nBars - DisplayScale;
		if (BarRight <= BarLeft)
			continue;

		const float32 Loudness = ToLoudness(m_pSpectrumAnalyzer->GetBar(iBar));
		const int BarHeight = CalculateBarHeight(Loudness, ContentHeight, DisplayScale);
		if (BarHeight > 0)
		{
			const float32 ColorBlend = FClamp01(Loudness * SPECTRUM_COLOR_SCALE);
			const FColor32 BarColor = FColorTransfer::ToSRGB8(FMath::Lerp(Colors.VisualizationLoLinear, Colors.VisualizationHiLinear, ColorBlend));
			PaintBar(pCanvas, BarLeft, BarRight, Bottom, BarHeight, DisplayScale, &m_SpectrumAttrib, BarColor);
		}

		if (bDrawPeak)
		{
			const int PeakHeight = CalculateBarHeight(m_SpectrumPeaks[iBar].m_Peak, ContentHeight, DisplayScale);
			if (PeakHeight > 0)
				PaintPeak(pCanvas, BarLeft, BarRight, Bottom, PeakHeight, DisplayScale, Colors.VisualizationHi);
		}
	}
}

// ----------------------------------------------------------------
// Function:	PaintPixelEffects
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintPixelEffects(FCanvas* pCanvas, const FCanvasRect& Rect, const LMetrics& Metrics) const
{
	if (!IsPixelEffectsActive())
		return;

	FCanvasRect ContentRect = Rect;
	ContentRect.TranslateLeft(Metrics.m_Layout.GetChannelX(0));
	ContentRect.TranslateTop(Metrics.m_Layout.m_HeaderHeight);
	m_PixelEffects.Paint(pCanvas, ContentRect);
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
APatternView::LBarLayout APatternView::CalcBarLayout(const APatternLayout& Layout, int DisplayScale)
{
	constexpr int LEVELS_DOT_SIZE = 3; // must match vu.fshader
	constexpr int NUM_LEVEL_BARS = 2;
	constexpr int BAR_GAP = 1;

	const int ColumnWidth = Layout.m_ColumnWidth / DisplayScale;
	const int MaxBarWidth = (ColumnWidth - (NUM_LEVEL_BARS + 1) * BAR_GAP) / NUM_LEVEL_BARS;
	const int BarWidth = FMax(LEVELS_DOT_SIZE, MaxBarWidth / LEVELS_DOT_SIZE * LEVELS_DOT_SIZE);
	const int Gap = BAR_GAP * DisplayScale;

	LBarLayout BarLayout;
	BarLayout.m_Width = BarWidth * DisplayScale;
	BarLayout.m_LeftX = (Layout.m_ColumnWidth - NUM_LEVEL_BARS * BarLayout.m_Width - (NUM_LEVEL_BARS - 1) * Gap) / 2;
	BarLayout.m_RightX = BarLayout.m_LeftX + BarLayout.m_Width + Gap;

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
