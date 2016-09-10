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

const char* aNotes[12] = { "C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-" };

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
	m_Attrib.SetBlendMode(F_GPU_BLENDMODE_REPLACE);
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

	for (int i = 0; i < pPlayer->GetNumChannels(); i++)
	{
		FSharedPtr<AChannelWidget> ChannelWidget = FClassFactory::Create<AChannelWidget>();
		ChannelWidget->Initialize(this, i);
		AddChild(ChannelWidget);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void AChannelWidget::Initialize(const AChannelView* pView, int iChannel)
{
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

	const FModuleAudioPlayer::LChannelInfo ChannelInfo = m_pView->m_pPlayer->GetChannelInfo(m_iChannel);
	const int VolumeL = int(ChannelInfo.m_VoiceVolumeL * 63 + 0.5f);
	const int VolumeR = int(ChannelInfo.m_VoiceVolumeR * 63 + 0.5f);

	m_VolumeL = (m_VolumeL + VolumeL) >> 1;
	m_VolumeR = (m_VolumeR + VolumeR) >> 1;

	pCanvas->PaintRect(Rect, FColor32(32, 32, 32));

	if (m_VolumeL > 0 || m_VolumeR > 0)
	{
		FCanvasRect VolumeLRect(0, 0, 16, m_VolumeL);
		FCanvasRect VolumeRRect(0, 0, 16, m_VolumeR);

		VolumeLRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_BOTTOM);
		VolumeRRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_BOTTOM);

		pCanvas->PaintComplex(VolumeLRect, FCanvasRect::SizeConstruct(1, 1), &m_pView->m_Attrib, aColors[VolumeL]);
		pCanvas->PaintComplex(VolumeRRect, FCanvasRect::SizeConstruct(1, 1), &m_pView->m_Attrib, aColors[VolumeR]);
	}

	const FColor32 TextColor = (ChannelInfo.m_pVoice && ChannelInfo.m_Volume) ? F_COLOR_WHITE : F_COLOR_GREY;
	pCanvas->PaintText(Rect, FStringFormat("%.2i", m_iChannel), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);

	Repaint();
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 AChannelWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return ivec2(32, 64);
}
