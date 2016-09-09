// ----------------------------------------------------------------
// File: channelview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/text/textprocessor.h>
#include "channelview.h"

F_CLASS_REGISTER(AChannelView);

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
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::Initialize(const FModuleAudioPlayer* pPlayer, const FModuleInfo* pInfo)
{
	m_pPlayer = pPlayer;
	m_pInfo = pInfo;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (m_pPlayer->IsPlaying())
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		//const FModuleFlowState& FlowState = m_pPlayer->GetFlow();
		const int nChannels = m_pPlayer->GetNumChannels();

		FCanvasRect ChannelRect = FCanvasRect::SizeConstruct(32, 128);
		ChannelRect.Align(Rect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);

		const int Spacing = 34;
		int x0 = Rect.GetLeft();
		int x1 = x0 + 32;

		for (int i = 0; i < nChannels; i++)
		{
			const FModuleAudioPlayer::LChannelInfo ChannelInfo = m_pPlayer->GetChannelInfo(i);

			const bool bPlaying = ChannelInfo.m_pVoice && ChannelInfo.m_Volume > 0;
			const FColor32 TextColor = bPlaying ? F_COLOR_WHITE : F_COLOR_GREY;

			FCanvasRect LayoutRect(x0, Rect.GetTop(), x1, Rect.GetTop() + 64 + pFont->GetSize());

			pCanvas->PaintRect(LayoutRect, FColor32(32, 32, 32));


			pCanvas->PaintText(LayoutRect, FStringFormat("%.2i", i), pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER);


			const int VolumeL = int(ChannelInfo.m_VoiceVolumeL * 63 + 0.5f);
			FCanvasRect VolumeLRect(x0 + 4, 0, x0 + 15, VolumeL);
			VolumeLRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_BOTTOM);
			pCanvas->PaintRect(VolumeLRect, aColors[VolumeL], F_GPU_BLENDMODE_REPLACE);

			const int VolumeR = int(ChannelInfo.m_VoiceVolumeR * 63 + 0.5f);
			FCanvasRect VolumeRRect(x1 - 15, 0, x1 - 4, VolumeR);
			VolumeRRect.Align(LayoutRect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_BOTTOM);
			pCanvas->PaintRect(VolumeRRect, aColors[VolumeR], F_GPU_BLENDMODE_REPLACE);

			x0 += Spacing;
			x1 += Spacing;
		}
	}

	Repaint();
}
