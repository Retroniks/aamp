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

static const char* g_aRowStrings[257] = {
	"00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "0A", "0B", "0C", "0D", "0E", "0F",
	"10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "1A", "1B", "1C", "1D", "1E", "1F",
	"20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "2A", "2B", "2C", "2D", "2E", "2F",
	"30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "3A", "3B", "3C", "3D", "3E", "3F",
	"40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "4A", "4B", "4C", "4D", "4E", "4F",
	"50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "5A", "5B", "5C", "5D", "5E", "5F",
	"60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "6A", "6B", "6C", "6D", "6E", "6F",
	"70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "7A", "7B", "7C", "7D", "7E", "7F",
	"80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "8A", "8B", "8C", "8D", "8E", "8F",
	"90", "91", "92", "93", "94", "95", "96", "97", "98", "99", "9A", "9B", "9C", "9D", "9E", "9F",
	"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9", "AA", "AB", "AC", "AD", "AE", "AF",
	"B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7", "B8", "B9", "BA", "BB", "BC", "BD", "BE", "BF",
	"C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "CA", "CB", "CC", "CD", "CE", "CF",
	"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7", "D8", "D9", "DA", "DB", "DC", "DD", "DE", "DF",
	"E0", "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8", "E9", "EA", "EB", "EC", "ED", "EE", "EF",
	"F0", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "FA", "FB", "FC", "FD", "FE", "FF",
	"100"
};

// ----------------------------------------------------------------
// Function:	ScaleToDisplay
// Description:	Scales a value expressed in unscaled pixels to the display scale
// ----------------------------------------------------------------
F_INLINE int ScaleToDisplay(int Value, float32 DisplayScale)
{
	return FMax(1, FMath::RoundToInt32(float32(Value) * DisplayScale));
}

// ----------------------------------------------------------------
// Function:	UnscaleFromDisplay
// Description:	Converts a scaled pixel size back to unscaled units, for texture coordinates
// ----------------------------------------------------------------
F_INLINE int UnscaleFromDisplay(int Value, float32 DisplayScale)
{
	return FMax(1, FMath::RoundToInt32(float32(Value) / DisplayScale));
}

// ----------------------------------------------------------------
// Function:	PeakFalloff
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE float32 PeakFalloff(const FTime& Time, const FTime& PeakTime)
{
	const float64 f = FMax(0.0, (Time - PeakTime).ToSecondsF64() - 0.5);
	return float32(60.0 * f*f*f*f);
}

// ----------------------------------------------------------------
// Function:	HasLetterEffects
// Description:	ST3, IT and 669 number their effects from A at 1 and the others use 0-9 followed by A-Z like FT2
// ----------------------------------------------------------------
F_INLINE static bool HasLetterEffects(const FModuleSong* pSong)
{
	return pSong->IsTracker(FModuleSong::TRACKER_ST3) || pSong->IsTracker(FModuleSong::TRACKER_IT) || pSong->IsTracker(FModuleSong::TRACKER_669);
}

// ----------------------------------------------------------------
// Function:	GetEffectChar
// Description:	Returns the effect character the tracker of the song shows
// ----------------------------------------------------------------
F_INLINE static char GetEffectChar(int Effect, bool bLetters)
{
	const int Value = bLetters ? Effect + 9 : Effect;

	if (Value < 10)
		return char('0' + Value);
	if (Value < 36)
		return char('A' + Value - 10);

	return '?';
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void APatternVis::Clear()
{
	m_Notes.Clear();
	m_iPattern = -1;
	m_nChannels = 0;
	m_nRows = 0;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void APatternVis::Update(const FModuleSong* pSong, const FModuleState& State)
{
	static const char* aNotes[12] = { "C-%X", "C#%X", "D-%X", "D#%X", "E-%X", "F-%X", "F#%X", "G-%X", "G#%X", "A-%X", "A#%X", "B-%X" };

	const int iPlayingPattern = State.GetPattern();
	if (iPlayingPattern == m_iPattern)
		return;

	const FModulePattern& Pattern = pSong->GetPattern(iPlayingPattern);

	m_iPattern = iPlayingPattern;
	m_nChannels = pSong->GetNumChannels();
	m_nRows = Pattern.GetNumRows();
	m_Notes.SetNum(m_nRows * m_nChannels);
	m_Notes.SetMemoryZero();

	// IT songs show note off, cut and fade like Impulse Tracker
	const bool bIT = pSong->IsTracker(FModuleSong::TRACKER_IT);

	// An effect 0 with a param is an arpeggio in PT and FT2 but means no effect in ST3 and IT
	const bool bLetters = HasLetterEffects(pSong);

	for (const FModuleNote& Note : Pattern.GetNotes())
	{
		if (bLetters ? Note.m_Effect != 0 : (Note.m_Effect != 0 || Note.m_EffectParam != 0))
			FStringTools::Copy(m_Notes[Note.m_Index].m_aEffect, FStringFormat("%c%.2X", GetEffectChar(Note.m_Effect, bLetters), Note.m_EffectParam).GetPtr(), 4);

		if (Note.m_NoteNumber >= 0)
		{
			if (Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF)
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, bIT ? "===" : "^^^", 4);
			else if (bIT && Note.m_NoteNumber == F_MOD_NOTE_CUT)
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, "^^^", 4);
			else if (bIT && Note.m_NoteNumber == F_MOD_NOTE_FADE)
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, "~~~", 4);
			else
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, FStringFormat(aNotes[Note.m_NoteNumber % 12], Note.m_NoteNumber / 12).GetPtr(), 4);
		}
	}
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

	m_bPlaying = false;

	if (m_pPlayer && m_pPlayer->IsPlaying())
	{
		const auto SampleClock = m_pAudioDriver->GetMixer().GetSampleClock();

		m_bPlaying = m_pPlayer->UpdateVisualization(SampleClock, m_FrameVis);

		if (m_bPlaying)
		{
			m_PatternVis.Update(m_pPlayer->GetSong(), m_FrameVis.m_State);

			if (m_Visualization == AVisualization::LEVELS || m_Visualization == AVisualization::LEVELS_WITH_PEAK || m_Visualization == AVisualization::STRIPE)
				UpdateLevels(DeltaTime);

			if (m_pSpectrumAnalyzer && (m_Visualization == AVisualization::SPECTRUM || m_Visualization == AVisualization::SPECTRUM_WITH_PEAK))
			{
				m_pSpectrumAnalyzer->Compute();
				UpdateSpectrumPeaks(DeltaTime);
			}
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
		m_pSpectrumAnalyzer->SetEnabled(Visualization == AVisualization::SPECTRUM || Visualization == AVisualization::SPECTRUM_WITH_PEAK);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	if (!m_bPlaying)
		return;

	F_ASSERT(m_pPlayer != nullptr);

	const FModuleState& State = m_FrameVis.m_State;
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const int nChannels = m_ChannelVisInfo.GetNum();

	const LMetrics Metrics = {
		CalcLayout(Rect.GetWidth()),
		FMax(1, pCanvas->GetTextProcessor().Measure("0", pFont, 0).x),
		pFont->GetSize(),
		GetUserInterface()->GetDisplayScale(),
	};

	const LColors Colors = {
		pStyleSheet->GetColor("NOTE"),
		pStyleSheet->GetColor("NOTELIGHT"),
		pStyleSheet->GetColor("NOTECURRENT"),
		pStyleSheet->GetColor("VISUALIZATION0"),
		pStyleSheet->GetColor("VISUALIZATION1"),
		pStyleSheet->GetColor("CHANNELON"),
		pStyleSheet->GetColor("CHANNELOFF"),
		pStyleSheet->GetColor("CHANNELMUTED"),
		pStyleSheet->GetColor("CHANNELBACKGROUND0"),
		pStyleSheet->GetColor("CHANNELBACKGROUND1"),
	};

	PaintBackground(pCanvas, Rect, nChannels, Metrics, Colors);
	PaintVisualization(pCanvas, Rect, nChannels, Metrics, Colors);
	PaintSpectrum(pCanvas, Rect, Metrics, Colors);
	PaintText(pCanvas, Rect, State, nChannels, pFont, Metrics, Colors);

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
		const LLayout Layout = CalcLayout(GetArranged().GetRect().GetWidth());
		const int x = GetArranged().GetLocalPosition(InputState.GetMousePosition()).x - Layout.m_GutterWidth;
		const int iSoloChannel = x >= 0 ? x / Layout.m_ColumnWidth : -1;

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
// Function:	GetColumnWidth
// Description:	Carried by a style so the display scale is applied when the sheet loads
// ----------------------------------------------------------------
int APatternView::GetColumnWidth() const
{
	const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();

	return FMax(1, pStyleSheet->FindStyle("APatternView.Column").m_FixedWidth);
}

// ----------------------------------------------------------------
// Function:	CalcLayout
// Description:	The effect is as wide as the note and shown when every channel fits with it, otherwise the columns only hold the note
// ----------------------------------------------------------------
APatternView::LLayout APatternView::CalcLayout(int Width) const
{
	const int NoteWidth = GetColumnWidth();
	const int EffectWidth = NoteWidth;
	const bool bShowEffect = NoteWidth + m_ChannelVisInfo.GetNum() * (NoteWidth + EffectWidth) <= Width;

	return { NoteWidth, NoteWidth, bShowEffect ? NoteWidth + EffectWidth : NoteWidth, bShowEffect };
}

// ----------------------------------------------------------------
// Function:	PaintBackground
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintBackground(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const FCanvasRect ChannelRect = GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		if (m_Visualization == AVisualization::STRIPE)
			pCanvas->PaintRect(ChannelRect, Colors.Bg0);
		else
			pCanvas->PaintRect(ChannelRect, (iChannel & 1) ? Colors.Bg1 : Colors.Bg0);
	}
}

// ----------------------------------------------------------------
// Function:	PaintVisualization
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintVisualization(FCanvas* pCanvas, const FCanvasRect& Rect, int nChannels, const LMetrics& Metrics, const LColors& Colors) const
{
	if (m_Visualization == AVisualization::OFF || m_Visualization == AVisualization::SPECTRUM || m_Visualization == AVisualization::SPECTRUM_WITH_PEAK)
		return;

	const int Inset = ScaleToDisplay(1, Metrics.m_DisplayScale);
	// Texture coordinates stay unscaled so the shader dot pattern keeps its apparent size
	// The width is whole 3 pixel pattern periods so a bar starts filled and ends empty and two bars never touch with filled pixels
	const int BarPatternWidth = FMax(3, UnscaleFromDisplay((Metrics.m_Layout.m_ColumnWidth - 3 * Inset) / 2, Metrics.m_DisplayScale) / 3 * 3);
	const int BarWidth = ScaleToDisplay(BarPatternWidth, Metrics.m_DisplayScale);
	// The bar pair is centered with one inset between the bars and the rest of the width goes to the outer edges
	const int LeftBarX = (Metrics.m_Layout.m_ColumnWidth - 2 * BarWidth - Inset) / 2;
	const int RightBarX = LeftBarX + BarWidth + Inset;

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const FCanvasRect ChannelRect = GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
		const LChannelVisInfo& rVisInfo = m_ChannelVisInfo[iChannel];
		const int aEnvelope[2] = { FMath::RoundToInt32(rVisInfo.m_aSmoothEnvelope[0]), FMath::RoundToInt32(rVisInfo.m_aSmoothEnvelope[1]) };

		F_ASSERT(ChannelInfo.m_NoteAge >= 0);
		const FColor32 ColorVisualization = FColorTransfer::ToSRGB8(FMath::Lerp(
			FColorTransfer::ToLinear(Colors.Vis0), FColorTransfer::ToLinear(Colors.Vis1),
			ChannelInfo.m_NoteAge / (ChannelInfo.m_NoteAge + 16.0f)));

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
						pCanvas->PaintLine(ivec2(ChannelRect.GetLeft() + LeftBarX, y), ivec2(ChannelRect.GetLeft() + LeftBarX + BarWidth, y), Colors.Vis0);
					else
						pCanvas->PaintLine(ivec2(ChannelRect.GetLeft() + RightBarX, y), ivec2(ChannelRect.GetLeft() + RightBarX + BarWidth, y), Colors.Vis0);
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
	SpectrumRect.TranslateLeft(Metrics.m_Layout.m_GutterWidth);

	const int nBars = m_pSpectrumAnalyzer->GetNumBars();
	const int TotalWidth = SpectrumRect.GetWidth();
	const int AreaHeight = SpectrumRect.GetHeight();
	const int Inset = ScaleToDisplay(1, Metrics.m_DisplayScale);
	// The peaks follow the analyzer on the player update, so they may be missing for a frame after a mode change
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

			const FColor32 BarColor = FColorTransfer::ToSRGB8(FMath::Lerp(
				FColorTransfer::ToLinear(Colors.Vis1), FColorTransfer::ToLinear(Colors.Vis0),
				FClamp01(Magnitude * 8.0f)));

			pCanvas->PaintCustom(ScreenRect, TextureRect, &m_SpectrumAttrib, BarColor);
		}

		if (bDrawPeak)
		{
			const int PeakHeight = FMath::RoundToInt32(m_SpectrumPeaks[iBar].m_Peak * float32(AreaHeight));
			if (PeakHeight > 0)
			{
				const int y = SpectrumRect.GetBottom() - PeakHeight - Inset;
				pCanvas->PaintLine(ivec2(BarLeft, y), ivec2(BarRight, y), Colors.Vis0);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	PaintText
// Description:	N/A
// ----------------------------------------------------------------
void APatternView::PaintText(FCanvas* pCanvas, const FCanvasRect& Rect, const FModuleState& State, int nChannels, const FFont* pFont, const LMetrics& Metrics, const LColors& Colors) const
{
	const int FontSize = Metrics.m_FontSize;
	const int Inset = ScaleToDisplay(1, Metrics.m_DisplayScale);

	for (int iChannel = -1; iChannel < nChannels; iChannel++)
	{
		// The gutter holding the row numbers comes before the first channel
		const FCanvasRect ChannelRect = iChannel < 0 ? GetGutterRect(Rect, Metrics) : GetChannelRect(Rect, Metrics, iChannel);
		if (!ChannelRect.Overlaps(Rect))
			break;

		FCanvasRect TextRect = ChannelRect;
		TextRect.TranslateTop(FontSize * 2 - Inset);

		const int nVisibleRows = TextRect.GetHeight() / FontSize;
		const int PlayingRow = State.GetLastRow();
		const int StartRow = PlayingRow - nVisibleRows / 2;
		const int EndRow = PlayingRow + nVisibleRows / 2;
		const int nRows = m_PatternVis.GetNumRows();

		FColor32 TextColor;
		TextRect.Translate(0, -FontSize * State.GetLastTick() / FMax(State.GetSpeed(), 1));

		for (int i = StartRow; i < EndRow; i++)
		{
			if (i >= 0 && i < nRows)
			{
				if (i != PlayingRow)
				{
					TextColor = (i & 7) ? Colors.Note : Colors.NoteLight;
					if (i > PlayingRow)
						TextColor.SetAlphaI8(128);
				}
				else
				{
					TextColor = Colors.NoteCurrent;
				}

				if (iChannel != -1)
				{
					const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];
					const int iNote = i * nChannels + iChannel;
					const FColor32& CellColor = ChannelInfo.m_bMuted ? Colors.ChannelMuted : TextColor;

					// The note stays centered in its own width and the effect gets the remainder
					FCanvasRect NoteRect = TextRect;
					NoteRect.TranslateRight(Metrics.m_Layout.m_NoteWidth - Metrics.m_Layout.m_ColumnWidth);
					pCanvas->PaintText(NoteRect, m_PatternVis.GetNoteText(iNote), pFont, CellColor, F_TEXTSTYLE_ALIGN_H_CENTER);

					if (Metrics.m_Layout.m_bShowEffect)
					{
						// The effect is dimmer than the note and an empty effect is dimmer still
						const bool bHasEffect = m_PatternVis.HasEffect(iNote);
						FColor32 EffectColor = CellColor;
						EffectColor.SetAlphaI8(uint8(EffectColor.GetAlphaI8() >> (bHasEffect ? 1 : 3)));

						// The empty effect is drawn without its blank letter at the same place as the blank would put it
						FCanvasRect EffectRect = TextRect;
						EffectRect.TranslateLeft(Metrics.m_Layout.m_NoteWidth + (bHasEffect ? 0 : Metrics.m_CharWidth));
						pCanvas->PaintText(EffectRect, m_PatternVis.GetEffectText(iNote), pFont, EffectColor, F_TEXTSTYLE_ALIGN_H_CENTER);
					}
				}
				else if (i <= 256)
				{
					pCanvas->PaintText(TextRect, g_aRowStrings[i], pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				}
				else
				{
					pCanvas->PaintText(TextRect, FStringFormat("%.2X", i), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				}
			}

			TextRect.Translate(0, FontSize);
		}

		if (iChannel != -1)
		{
			const auto& ChannelInfo = m_FrameVis.m_aChannels[iChannel];

			if (!ChannelInfo.m_bMuted)
			{
				const bool bVoicePlayingWithVolume = ChannelInfo.m_bPlaying && (ChannelInfo.m_aOutput[0] > 0 || ChannelInfo.m_aOutput[1] > 0);
				TextColor = bVoicePlayingWithVolume ? Colors.ChannelOn : Colors.ChannelOff;
				pCanvas->PaintText(ChannelRect, FStringFormat("%.2i", iChannel), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
			}
			else
			{
				pCanvas->PaintText(ChannelRect, "XX", pFont, Colors.ChannelMuted, F_TEXTSTYLE_ALIGN_H_CENTER);
			}
		}
	}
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
	ChannelRect.Translate(Metrics.m_Layout.m_GutterWidth + iChannel * Metrics.m_Layout.m_ColumnWidth, 0);

	return ChannelRect;
}
