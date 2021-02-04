// ----------------------------------------------------------------
// File: channelview.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/input/inputdrv.h>
#include <framework/audio/mod/mod_voice.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/graphics/renderer/commonprogramconstants.h>
#include "channelview.h"

F_CLASS_REGISTER(AChannelView);

const int ColumnWidth = 25;
const int ColumnWidthHalf = ColumnWidth / 2;

const char* g_aRowStrings[257] = {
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
// Function:	PeakFalloff
// Description: N/A
// ----------------------------------------------------------------
F_INLINE fp32 PeakFalloff(const FTime& Time, const FTime& m_PeakTime)
{
	const fp32 f = FMax(0.0f, fp32(Time - m_PeakTime) - 0.5f);
	return f*f*f*f;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void APatternVis::Update(const FModuleSong* pSong, const FModuleFlowState& FlowState)
{
	static const char* aNotes[12] = { "C-%X", "C#%X", "D-%X", "D#%X", "E-%X", "F-%X", "F#%X", "G-%X", "G#%X", "A-%X", "A#%X", "B-%X" };

	const int iPlayingPattern = FlowState.GetPattern();
	if (iPlayingPattern == m_iPattern)
		return;

	const FModulePattern& Pattern = pSong->GetPattern(iPlayingPattern);

	m_iPattern = iPlayingPattern;
	m_nChannels = pSong->GetNumChannels();
	m_nRows = Pattern.GetNumRows();
	m_Notes.SetNum(m_nRows * m_nChannels);
	m_Notes.SetMemoryZero();

	for (const FModuleNote& Note : Pattern.GetNotes())
	{
		if (Note.m_NoteNumber >= 0)
		{
			if (Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF)
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, "^^^", 4);
			else
				FStringTools::Copy(m_Notes[Note.m_Index].m_aText, FStringFormat(aNotes[Note.m_NoteNumber % 12], Note.m_NoteNumber / 12).GetPtr(), 4);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AChannelView
// Description: N/A
// ----------------------------------------------------------------
AChannelView::AChannelView() : m_pPlayer(nullptr), m_pInfo(nullptr), m_Visualization(0), m_bPlaying(false)
{
	m_Attrib.SetProgram("vu");
	m_Attrib.SetBlendMode(F_GPU_BLENDMODE_ALPHABLEND);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Initialize(FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo)
{
	m_bPlaying = false;
	m_pPlayer = pPlayer;
	m_pInfo = pInfo;
	m_PatternVis.Clear();

	if (pPlayer)
		m_ChannelVisInfo.SetNum(pPlayer->GetNumChannels());
	else
		m_ChannelVisInfo.Clear();
}

// ----------------------------------------------------------------
// Function:	UpdatePlayerState
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::UpdatePlayerState()
{
	const bool bWasPlaying = m_bPlaying;

	m_bPlaying = false;

	if (m_pPlayer)
	{
		m_pPlayer->Lock();

		if (m_pPlayer->IsPlaying() && m_pPlayer->HasPlayedFirstFrame())
		{
			m_bPlaying = true;
			m_FlowState = m_pPlayer->GetFlow();
			F_ASSERT(m_FlowState.GetSpeed() > 0);

			for (int i = m_pPlayer->GetNumChannels(); i--;)
				m_aChannelInfo[i] = m_pPlayer->GetChannelInfo(i);
		}

		m_pPlayer->Unlock();

		if (m_bPlaying)
			m_PatternVis.Update(m_pPlayer->GetSong(), m_FlowState);

		if (m_bPlaying != bWasPlaying)
			Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (!m_bPlaying)
		return;

	F_ASSERT(m_pPlayer != nullptr);

	const FColor32& ColorNote = pStyleSheet->GetColor("NOTE");
	const FColor32& ColorNoteLight = pStyleSheet->GetColor("NOTELIGHT");
	const FColor32& ColorNoteCurrent = pStyleSheet->GetColor("NOTECURRENT");
	const FColor32& ColorVisualization0 = pStyleSheet->GetColor("VISUALIZATION0");
	const FColor32& ColorVisualization1 = pStyleSheet->GetColor("VISUALIZATION1");
	const FColor32& ColorChannelOn = pStyleSheet->GetColor("CHANNELON");
	const FColor32& ColorChannelOff = pStyleSheet->GetColor("CHANNELOFF");
	const FColor32& ColorChannelMuted = pStyleSheet->GetColor("CHANNELMUTED");
	const FColor32& ColorChannelBackground0 = pStyleSheet->GetColor("CHANNELBACKGROUND0");
	const FColor32& ColorChannelBackground1 = pStyleSheet->GetColor("CHANNELBACKGROUND1");
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const int FontSize = pFont->GetSize();
	const int nChannels = m_pPlayer->GetNumChannels();

	FCanvasRect ChannelRect = FCanvasRect::SizeConstruct(ColumnWidth, Rect.GetHeight());

	// Paint background
	ChannelRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
	ChannelRect.Translate(ChannelRect.GetWidth(), 0);

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		if (m_Visualization & A_VIS_STRIPE)
			pCanvas->PaintRect(ChannelRect, ColorChannelBackground0);
		else
			pCanvas->PaintRect(ChannelRect, (iChannel & 1) ? ColorChannelBackground1 : ColorChannelBackground0);

		ChannelRect.Translate(ChannelRect.GetWidth(), 0);
		if (!ChannelRect.Overlaps(Rect))
			break;
	}

	// Paint visualization
	if (m_Visualization)
	{
		ChannelRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
		ChannelRect.Translate(ChannelRect.GetWidth(), 0);

		for (int iChannel = 0; iChannel < nChannels; iChannel++)
		{
			const FModuleAudioPlayer::LChannelInfo& ChannelInfo = m_aChannelInfo[iChannel];
			const FModuleVoice* pVoice = ChannelInfo.m_pVoice;
			const bool bVoicePlaying = pVoice && pVoice->IsPlaying();

			LChannelVisInfo& rVisInfo = m_ChannelVisInfo[iChannel];

			F_ASSERT(ChannelInfo.m_NoteAge >= 0);
			FColor32 ColorVisualization = ColorVisualization0;
			ColorVisualization.LerpTo(ColorVisualization1, ChannelInfo.m_NoteAge / (ChannelInfo.m_NoteAge + 16.0f));

			int aEnvelope[2] = { 0, 0 };
			if (bVoicePlaying)
			{
				const fp32 RMS = pVoice->GetRMS();
				aEnvelope[0] = int(FMath::Sqrt(RMS * pVoice->GetVolume(0)) * 255 + 0.5f);
				aEnvelope[1] = int(FMath::Sqrt(RMS * pVoice->GetVolume(1)) * 255 + 0.5f);
			}

			rVisInfo.m_aSmoothEnvelope[0] = (rVisInfo.m_aSmoothEnvelope[0] + aEnvelope[0]) >> 1;
			rVisInfo.m_aSmoothEnvelope[1] = (rVisInfo.m_aSmoothEnvelope[1] + aEnvelope[1]) >> 1;

			if (m_Visualization & A_VIS_BAR)
			{
				if (rVisInfo.m_aSmoothEnvelope[0] > 0)
				{
					FCanvasRect TextureRect(0, rVisInfo.m_aSmoothEnvelope[0], ColumnWidthHalf - 1, 0);
					FCanvasRect ScreenRect(0, 0, ColumnWidthHalf - 1, rVisInfo.m_aSmoothEnvelope[0]);
					ScreenRect.Align(ChannelRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
					ScreenRect.Translate(1, 0);
					pCanvas->PaintComplex(ScreenRect, TextureRect, &m_Attrib, ColorVisualization);
				}
				if (rVisInfo.m_aSmoothEnvelope[1] > 0)
				{
					FCanvasRect TextureRect(0, rVisInfo.m_aSmoothEnvelope[1], ColumnWidthHalf - 1, 0);
					FCanvasRect ScreenRect(0, 0, ColumnWidthHalf - 1, rVisInfo.m_aSmoothEnvelope[1]);
					ScreenRect.Align(ChannelRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_BOTTOM);
					ScreenRect.Translate(-1, 0);
					pCanvas->PaintComplex(ScreenRect, TextureRect, &m_Attrib, ColorVisualization);
				}
			}

			if (m_Visualization & A_VIS_PEAK)
			{
				const FTime Time = FSystem::GetTime();

				if (rVisInfo.m_aSmoothEnvelope[0] > rVisInfo.m_PeakL)
				{
					rVisInfo.m_PeakL = (fp32)aEnvelope[0];
					rVisInfo.m_PeakLTime = Time;
				}
				else if (rVisInfo.m_PeakL > 0)
					rVisInfo.m_PeakL -= PeakFalloff(Time, rVisInfo.m_PeakLTime);

				if (rVisInfo.m_aSmoothEnvelope[1] > rVisInfo.m_PeakR)
				{
					rVisInfo.m_PeakR = (fp32)aEnvelope[1];
					rVisInfo.m_PeakRTime = Time;
				}
				else if (rVisInfo.m_PeakR > 0)
					rVisInfo.m_PeakR -= PeakFalloff(Time, rVisInfo.m_PeakRTime);

				if (rVisInfo.m_PeakL > 0)
				{
					const int y = ChannelRect.GetBottom() - FMath::RoundInt(rVisInfo.m_PeakL);
					pCanvas->PaintLine(ivec2(ChannelRect.GetLeft() + 1, y), ivec2(ChannelRect.GetLeft() + ColumnWidthHalf, y), ColorVisualization0);
				}
				if (rVisInfo.m_PeakR > 0)
				{
					const int y = ChannelRect.GetBottom() - FMath::RoundInt(rVisInfo.m_PeakR);
					pCanvas->PaintLine(ivec2(ChannelRect.GetRight() - ColumnWidthHalf, y), ivec2(ChannelRect.GetRight() - 1, y), ColorVisualization0);
				}
			}

			if (m_Visualization & A_VIS_STRIPE)
			{
				const int HalfWidth = ChannelRect.GetWidth() >> 1;

				if (rVisInfo.m_aSmoothEnvelope[0] > 0)
				{
					FCanvasRect RectL = ChannelRect;
					RectL.TranslateRight(-HalfWidth - 1);
					pCanvas->PaintRect(RectL, FColor32(ColorVisualization, (uint8)rVisInfo.m_aSmoothEnvelope[0]));
				}
				if (rVisInfo.m_aSmoothEnvelope[1] > 0)
				{
					FCanvasRect RectR = ChannelRect;
					RectR.TranslateLeft(HalfWidth + 1);
					pCanvas->PaintRect(RectR, FColor32(ColorVisualization, (uint8)rVisInfo.m_aSmoothEnvelope[1]));
				}
			}

			ChannelRect.Translate(ChannelRect.GetWidth(), 0);
			if (!ChannelRect.Overlaps(Rect))
				break;
		}
	}

	// Paint text
	ChannelRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);

	for (int iChannel = -1; iChannel < nChannels; iChannel++)
	{
		FCanvasRect TextRect = ChannelRect;
		TextRect.TranslateTop(FontSize * 2 - 1);

		const FModuleFlowState& FlowState = m_FlowState;
		const int nVisibleRows = TextRect.GetHeight() /	FontSize;
		const int PlayingRow = FlowState.GetLastRow();
		const int StartRow = PlayingRow - nVisibleRows/2;
		const int EndRow = PlayingRow + nVisibleRows/2;
		const int nRows = m_PatternVis.GetNumRows();

		FColor32 TextColor;
		TextRect.Translate(0, -FontSize * FlowState.GetLastTick() / FlowState.GetSpeed());

		for (int i = StartRow; i < EndRow; i++)
		{
			if (i >= 0 && i < nRows)
			{
				if (i != PlayingRow)
				{
					TextColor = (i & 7) ? ColorNote : ColorNoteLight;
					if (i > PlayingRow)
						TextColor.SetAlphaI8(128);
				}
				else
					TextColor = ColorNoteCurrent;

				if (iChannel != -1)
				{
					const FModuleAudioPlayer::LChannelInfo& ChannelInfo = m_aChannelInfo[iChannel];
					const int iNote = i * nChannels + iChannel;

					pCanvas->PaintText(TextRect, m_PatternVis.GetNoteText(iNote), pFont, ChannelInfo.m_bMute ? ColorChannelMuted : TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				}
				else if (i <= 256)
					pCanvas->PaintText(TextRect, g_aRowStrings[i], pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				else
					pCanvas->PaintText(TextRect, FStringFormat("%.2X", i), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
			}

			TextRect.Translate(0, FontSize);
		}

		if (iChannel != -1)
		{
			const FModuleAudioPlayer::LChannelInfo& ChannelInfo = m_aChannelInfo[iChannel];

			if (!ChannelInfo.m_bMute)
			{
				const FModuleVoice* pVoice = ChannelInfo.m_pVoice;
				const bool bVoicePlaying = pVoice && pVoice->IsPlaying();
				TextColor = (bVoicePlaying && (ChannelInfo.m_VolumeL > 0 || ChannelInfo.m_VolumeR > 0)) ? ColorChannelOn : ColorChannelOff;
				pCanvas->PaintText(ChannelRect, FStringFormat("%.2i", iChannel), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
			}
			else
				pCanvas->PaintText(ChannelRect, "XX", pFont, ColorChannelMuted, F_TEXTSTYLE_ALIGN_H_CENTER);

		}

		ChannelRect.Translate(ChannelRect.GetWidth(), 0);
		if (!ChannelRect.Overlaps(Rect))
			break;
	}

	Repaint();
}

// ----------------------------------------------------------------
// Function:	OnMouseDoubleClick
// Description: N/A
// ----------------------------------------------------------------
bool AChannelView::OnMouseDoubleClick(const FInputState& InputState, int Button)
{
	if (Button == 0 && m_pPlayer)
	{
		const int iChannel = GetArranged().GetLocalPosition(InputState.GetMousePosition()).x / ColumnWidth - 1;
		if (iChannel >= 0 && iChannel < m_pPlayer->GetNumChannels())
			m_pPlayer->SetChannelMute(iChannel, !m_pPlayer->IsChannelMuted(iChannel));

		return true;
	}

	return false;
}
