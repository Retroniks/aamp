// ----------------------------------------------------------------
// File: channelview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/graphics/renderer/commonprogramconstants.h>
#include "channelview.h"

F_CLASS_REGISTER(AChannelView);
F_CLASS_REGISTER(AChannelWidget);

const char* aNotes[12] = { "C-%X", "C#%X", "D-%X", "D#%X", "E-%X", "F-%X", "F#%X", "G-%X", "G#%X", "A-%X", "A#%X", "B-%X" };

const vec3 aColors[64] = {
	{ 0.0000, 1.0000, 0.0000 }, { 0.0314, 1.0000, 0.0000 }, { 0.0627, 1.0000, 0.0000 }, { 0.0941, 1.0000, 0.0000 },
	{ 0.1255, 1.0000, 0.0000 }, { 0.1569, 1.0000, 0.0000 }, { 0.1882, 1.0000, 0.0000 }, { 0.2196, 1.0000, 0.0000 },
	{ 0.2510, 1.0000, 0.0000 }, { 0.2824, 1.0000, 0.0000 }, { 0.3137, 1.0000, 0.0000 }, { 0.3490, 1.0000, 0.0000 },
	{ 0.3804, 1.0000, 0.0000 }, { 0.4118, 1.0000, 0.0000 }, { 0.4431, 1.0000, 0.0000 }, { 0.4745, 1.0000, 0.0000 },
	{ 0.5059, 1.0000, 0.0000 }, { 0.5373, 1.0000, 0.0000 }, { 0.5686, 1.0000, 0.0000 }, { 0.6000, 1.0000, 0.0000 },
	{ 0.6314, 1.0000, 0.0000 }, { 0.6627, 1.0000, 0.0000 }, { 0.6980, 1.0000, 0.0000 }, { 0.7294, 1.0000, 0.0000 },
	{ 0.7608, 1.0000, 0.0000 }, { 0.7922, 1.0000, 0.0000 }, { 0.8235, 1.0000, 0.0000 }, { 0.8549, 1.0000, 0.0000 },
	{ 0.8863, 1.0000, 0.0000 }, { 0.9176, 1.0000, 0.0000 }, { 0.9490, 1.0000, 0.0000 }, { 0.9804, 1.0000, 0.0000 },
	{ 1.0000, 0.9804, 0.0000 }, { 1.0000, 0.9490, 0.0000 }, { 1.0000, 0.9176, 0.0000 }, { 1.0000, 0.8863, 0.0000 },
	{ 1.0000, 0.8549, 0.0000 }, { 1.0000, 0.8235, 0.0000 }, { 1.0000, 0.7922, 0.0000 }, { 1.0000, 0.7608, 0.0000 },
	{ 1.0000, 0.7294, 0.0000 }, { 1.0000, 0.6980, 0.0000 }, { 1.0000, 0.6627, 0.0000 }, { 1.0000, 0.6314, 0.0000 },
	{ 1.0000, 0.6000, 0.0000 }, { 1.0000, 0.5686, 0.0000 }, { 1.0000, 0.5373, 0.0000 }, { 1.0000, 0.5059, 0.0000 },
	{ 1.0000, 0.4745, 0.0000 }, { 1.0000, 0.4431, 0.0000 }, { 1.0000, 0.4118, 0.0000 }, { 1.0000, 0.3804, 0.0000 },
	{ 1.0000, 0.3490, 0.0000 }, { 1.0000, 0.3137, 0.0000 }, { 1.0000, 0.2824, 0.0000 }, { 1.0000, 0.2510, 0.0000 },
	{ 1.0000, 0.2196, 0.0000 }, { 1.0000, 0.1882, 0.0000 }, { 1.0000, 0.1569, 0.0000 }, { 1.0000, 0.1255, 0.0000 },
	{ 1.0000, 0.0941, 0.0000 }, { 1.0000, 0.0627, 0.0000 }, { 1.0000, 0.0314, 0.0000 }, { 1.0000, 0.0000, 0.0000 }
};

// ----------------------------------------------------------------
// Function:	AChannelView
// Description: N/A
// ----------------------------------------------------------------
AChannelView::AChannelView() : m_pPlayer(nullptr), m_pInfo(nullptr)
{
	m_Attrib.SetProgram("vu");
	m_Attrib.SetBlendMode(F_GPU_BLENDMODE_ALPHAADD);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Initialize(const FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo)
{
	m_pPlayer = pPlayer;
	m_pInfo = pInfo;

	RemoveAllChildren();

	for (int i = -1; i < pPlayer->GetNumChannels(); i++)
	{
		FSharedPtr<AChannelWidget> ChannelWidget = FClassFactory::Create<AChannelWidget>();
		ChannelWidget->Initialize(this, i);
		AddChild(ChannelWidget);
	}
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	if (m_pPlayer && m_pPlayer->IsPlaying())
		LSuperClass::OnArrange(pStyleSheet, pTextProcessor, rArrangedWidget);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void AChannelWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const FModuleSong* pSong = m_pView->m_pPlayer->GetSong();
	const FModuleFlowState& FlowState = m_pView->m_pPlayer->GetFlow();
	const int FontSize = pFont->GetSize();

	// Volume and channel number
	if (m_iChannel != -1)
	{
		const FModuleAudioPlayer::LChannelInfo ChannelInfo = m_pView->m_pPlayer->GetChannelInfo(m_iChannel);
		const int VolumeL = int(ChannelInfo.m_VoiceVolumeL * 63 + 0.5f);
		const int VolumeR = int(ChannelInfo.m_VoiceVolumeR * 63 + 0.5f);

		m_VolumeL = (m_VolumeL + VolumeL) >> 1;
		m_VolumeR = (m_VolumeR + VolumeR) >> 1;

		pCanvas->PaintRect(Rect, FColor32(32, 32, 32));

		if (m_VolumeL > 0 || m_VolumeR > 0)
		{
			FCanvasRect VolumeLRect(0, 0, 12, m_VolumeL);
			FCanvasRect VolumeRRect(0, 0, 12, m_VolumeR);

			VolumeLRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
			VolumeRRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_BOTTOM);

			static FCanvasRect TextureRect = FCanvasRect::PositionConstruct(0, 1, 1, 0);
			pCanvas->PaintComplex(VolumeLRect, TextureRect, &m_pView->m_Attrib, aColors[VolumeL]);
			pCanvas->PaintComplex(VolumeRRect, TextureRect, &m_pView->m_Attrib, aColors[VolumeR]);
		}

		const FColor32 TextColor = (ChannelInfo.m_pVoice && ChannelInfo.m_Volume) ? F_COLOR_WHITE : F_COLOR_GREY;
		pCanvas->PaintText(Rect, FStringFormat("%.2i", m_iChannel), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
	}

	// Notes
	{
		FCanvasRect TextRect = Rect;
		TextRect.MoveTopEdge(FontSize);
		TextRect.MoveBottomEdge(-64);

		const FModulePattern& Pattern = pSong->GetPattern(FlowState.GetPattern());
		const int nVisibleRows = TextRect.GetHeight() /	FontSize;
		const int PlayingRow = FlowState.GetPlayingRow();
		const int StartRow = FlowState.GetPlayingRow() - nVisibleRows/2;
		const int EndRow = FlowState.GetPlayingRow() + nVisibleRows/2;
		const int nRows = Pattern.GetNumRows();
		const int nChannels = pSong->GetNumChannels();

		for (int i = StartRow; i <= EndRow; i++)
		{
			if (i >= 0 && i < nRows)
			{
				const FColor32 TextColor = i == PlayingRow ? FColor32(255, 255, 0) : ((i & 7) == 0 ? F_COLOR_WHITE : F_COLOR_GREY);

				if (m_iChannel != -1)
				{
					const int iNote = i * nChannels + m_iChannel;
					const FModuleNote& Note = Pattern.GetNote(iNote, m_NoteCache);

					if (Note.m_NoteNumber >= 0)
					{
						if (Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF)
							pCanvas->PaintText(TextRect, "^^^", pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
						else
							pCanvas->PaintText(TextRect, FStringFormat(aNotes[Note.m_NoteNumber % 12], Note.m_NoteNumber / 12), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
					}
					//else if (Note.m_Effect != 0)
					//	pCanvas->PaintText(TextRect, FStringFormat("%X%.2X", Note.m_Effect & 15, Note.m_EffectParam), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);
				}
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
