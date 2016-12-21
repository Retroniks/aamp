// ----------------------------------------------------------------
// File: channelview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/audio/mixer/voice.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/graphics/renderer/commonprogramconstants.h>
#include "channelview.h"

F_CLASS_REGISTER(AChannelView);
F_CLASS_REGISTER(AChannelWidget);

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
void AChannelView::Initialize(const FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo)
{
	m_bPlaying = false;
	m_pPlayer = pPlayer;
	m_pInfo = pInfo;
	m_PatternVis.Clear();

	RemoveAllChildren();

	for (int i = -1; i < pPlayer->GetNumChannels(); i++)
	{
		FSharedPtr<AChannelWidget> ChannelWidget = New<AChannelWidget>();
		ChannelWidget->Initialize(this, i);
		AddChild(ChannelWidget);
	}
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
		{
			m_PatternVis.Update(m_pPlayer->GetSong(), m_FlowState);

			if (!bWasPlaying)
				Rearrange();
		}
	}
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	if (m_bPlaying)
		LSuperClass::Arrange(pStyleSheet, pTextProcessor);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Paint(const FStyleSheet* pStyleSheet, FCanvas*, const FCanvasRect&, int PaintFlags) const
{
	// Cache colors to avoid getting them for every channel
	m_ColorRow = pStyleSheet->GetColor("ROW");
	m_ColorRowLight = pStyleSheet->GetColor("ROWLIGHT");
	m_ColorRowPlaying = pStyleSheet->GetColor("ROWPLAYING");
	m_ColorVisualization = pStyleSheet->GetColor("VISUALIZATION");
	m_ColorChannelBackground0 = pStyleSheet->GetColor("CHANNELBACKGROUND0");
	m_ColorChannelBackground1 = pStyleSheet->GetColor("CHANNELBACKGROUND1");
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	PeakFalloff
// Description: N/A
// ----------------------------------------------------------------
F_INLINE fp32 PeakFalloff(const FTime& Time, const FTime& m_PeakLTime)
{
	const fp32 f = FMax(0.0f, fp32(Time - m_PeakLTime) - 1.0f);
	return f*f*f*f;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void AChannelWidget::Initialize(const AChannelView* pView, int iChannel)
{
	GetFlagsRef().Add(FWidget::FLAG_NO_CLIP);
	GetFlagsRef().Add(FWidget::FLAG_NO_NEW_LAYER);

	m_pView = pView;
	m_iChannel = iChannel;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void AChannelWidget::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const int FontSize = pFont->GetSize();

	// Volume and channel number
	if (m_iChannel != -1)
	{
		const FModuleAudioPlayer::LChannelInfo& ChannelInfo = m_pView->m_aChannelInfo[m_iChannel];
		const FVoice* pVoice = ChannelInfo.m_pVoice;
		const bool bVoicePlaying = pVoice && pVoice->IsPlaying();
		const int Visualization = m_pView->m_Visualization;

		if (Visualization & A_VIS_STRIPE)
			pCanvas->PaintRect(Rect, m_pView->m_ColorChannelBackground0);
		else
			pCanvas->PaintRect(Rect, (m_iChannel & 1) ? m_pView->m_ColorChannelBackground1 : m_pView->m_ColorChannelBackground0);

		if (Visualization)
		{
			int aEnvelope[2] = { 0, 0 };
			if (bVoicePlaying)
			{
				const fp32 RMS = pVoice->GetRMS();
				aEnvelope[0] = int(FMath::Sqrt(RMS * pVoice->GetVolume(0)) * 128 + 0.5f);
				aEnvelope[1] = int(FMath::Sqrt(RMS * pVoice->GetVolume(1)) * 128 + 0.5f);
			}

			m_aSmoothEnvelope[0] = (m_aSmoothEnvelope[0] + aEnvelope[0]) >> 1;
			m_aSmoothEnvelope[1] = (m_aSmoothEnvelope[1] + aEnvelope[1]) >> 1;

			if (Visualization & A_VIS_BAR)
			{
				static FCanvasRect TextureRect = FCanvasRect::PositionConstruct(0, 1, 1, 0);

				if (m_aSmoothEnvelope[0] > 0)
				{
					FCanvasRect VisRect(0, 0, 12, m_aSmoothEnvelope[0]);
					VisRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
					pCanvas->PaintComplex(VisRect, TextureRect, &m_pView->m_Attrib, FColor32(m_pView->m_ColorVisualization, uint8(96 + m_aSmoothEnvelope[0])));
				}
				if (m_aSmoothEnvelope[1] > 0)
				{
					FCanvasRect VisRect(0, 0, 12, m_aSmoothEnvelope[1]);
					VisRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_BOTTOM);
					pCanvas->PaintComplex(VisRect, TextureRect, &m_pView->m_Attrib, FColor32(m_pView->m_ColorVisualization, uint8(96 + m_aSmoothEnvelope[1])));
				}
			}

			if (Visualization & A_VIS_PEAK)
			{
				const FTime Time = FSystem::GetTime();

				if (m_aSmoothEnvelope[0] > m_PeakL)
				{
					m_PeakL = (fp32)m_aSmoothEnvelope[0];
					m_PeakLTime = Time;
				}
				else if (m_PeakL > 0)
					m_PeakL -= PeakFalloff(Time, m_PeakLTime);

				if (m_aSmoothEnvelope[1] > m_PeakR)
				{
					m_PeakR = (fp32)m_aSmoothEnvelope[1];
					m_PeakRTime = Time;
				}
				else if (m_PeakR > 0)
					m_PeakR -= PeakFalloff(Time, m_PeakRTime);

				if (m_PeakL > 0)
				{
					const int y = Rect.GetBottom() - FMath::RoundInt(m_PeakL);
					pCanvas->PaintLine(ivec2(Rect.GetLeft(), y), ivec2(Rect.GetLeft() + 12, y), m_pView->m_ColorVisualization);
				}
				if (m_PeakR > 0)
				{
					const int y = Rect.GetBottom() - FMath::RoundInt(m_PeakR);
					pCanvas->PaintLine(ivec2(Rect.GetRight() - 12, y), ivec2(Rect.GetRight(), y), m_pView->m_ColorVisualization);
				}
			}

			if (Visualization & A_VIS_STRIPE)
			{
				const int HalfWidth = Rect.GetWidth() >> 1;

				if (m_aSmoothEnvelope[0] > 0)
				{
					FCanvasRect RectL = Rect;
					RectL.MoveRightEdge(-HalfWidth);
					pCanvas->PaintRect(RectL, FColor32(m_pView->m_ColorVisualization, (uint8)m_aSmoothEnvelope[0]));
				}
				if (m_aSmoothEnvelope[1] > 0)
				{
					FCanvasRect RectR = Rect;
					RectR.MoveLeftEdge(HalfWidth);
					pCanvas->PaintRect(RectR, FColor32(m_pView->m_ColorVisualization, (uint8)m_aSmoothEnvelope[1]));
				}
			}
		}

		const FColor32 TextColor = (bVoicePlaying && (ChannelInfo.m_VolumeL > 0 || ChannelInfo.m_VolumeR > 0)) ? F_COLOR_WHITE : F_COLOR_GREY;
		pCanvas->PaintText(Rect, FStringFormat("%.2i", m_iChannel), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
	}

	// Notes
	{
		FCanvasRect TextRect = Rect;
		TextRect.MoveTopEdge(FontSize * 2 - 1);

		const FModuleFlowState& FlowState = m_pView->m_FlowState;
		const int nVisibleRows = TextRect.GetHeight() /	FontSize;
		const int PlayingRow = FlowState.GetLastRow();
		const int StartRow = PlayingRow - nVisibleRows/2;
		const int EndRow = PlayingRow + nVisibleRows/2;
		const int nRows = m_pView->m_PatternVis.GetNumRows();
		const int nChannels = m_pView->m_PatternVis.GetNumChannels();

		const FColor32 ColorRow = m_pView->m_ColorRow;
		const FColor32 ColorRowLight = m_pView->m_ColorRowLight;
		const FColor32 ColorRowPlaying = m_pView->m_ColorRowPlaying;
		FColor32 TextColor;

		TextRect -= ivec2(0, FontSize * FlowState.GetLastTick() / FlowState.GetSpeed());

		for (int i = StartRow; i < EndRow; i++)
		{
			if (i >= 0 && i < nRows)
			{
				if (i != PlayingRow)
				{
					TextColor = (i & 7) ? ColorRow : ColorRowLight;
					if (i > PlayingRow)
						TextColor.SetAlphaI8(128);
				}
				else
					TextColor = ColorRowPlaying;

				if (m_iChannel != -1)
				{
					const int iNote = i * nChannels + m_iChannel;
					pCanvas->PaintText(TextRect, m_pView->m_PatternVis.GetNoteText(iNote), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				}
				else if (i <= 256)
					pCanvas->PaintText(TextRect, g_aRowStrings[i], pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				else
					pCanvas->PaintText(TextRect, FStringFormat("%.2X", i), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
			}

			TextRect += ivec2(0, FontSize);
		}
	}

	if (m_iChannel == -1)
		pCanvas->NewLayer();

	Repaint();
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 AChannelWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return ivec2(24, LayoutSize.y);
}
