// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/layout/ui_filllayout.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/graphics/gpu/gpu_attribute.h>

// Visualization modes
enum
{
	A_VISUALIZATION_BAR		= F_BIT(0),
	A_VISUALIZATION_PEAK	= F_BIT(1),
	A_VISUALIZATION_STRIPE	= F_BIT(2)
};

class FAudioDriver;

// ----------------------------------------------------------------
// Class:		APatternVis
// Description: N/A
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
	FArrayPOD<ANote> m_Notes;
	int m_iPattern;
	int m_nChannels;
	int m_nRows;
};

// ----------------------------------------------------------------
// Class:		AChannelView
// Description: N/A
// ----------------------------------------------------------------
class AChannelView : public FFillLayout
{
	F_CLASS_DECLARE(AChannelView, FFillLayout);

	struct LChannelVisInfo
	{
		LChannelVisInfo() { FMemory::Zero(*this); }

		int m_aSmoothEnvelope[2];
		fp32 m_PeakL;
		fp32 m_PeakR;
		FTime m_PeakLTime;
		FTime m_PeakRTime;
	};

public:
	AChannelView();

	void Initialize(FAudioDriver* pAudioDriver, FModuleAudioPlayer*, const FModuleInfo*);
	void UpdatePlayerState();
	void SetVisualization(int Visualization) { m_Visualization = Visualization; }

	virtual void Paint(const FStyleSheet*, FCanvas*, const FCanvasRect&, int PaintFlags) const override;
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	virtual bool OnMouseMove(const FInputState&) override;

	const FModuleState& GetState() const { return m_FrameVis.m_State; }

private:
	FAudioDriver* m_pAudioDriver = nullptr;
	FModuleAudioPlayer* m_pPlayer = nullptr;
	FModuleInfo const* m_pInfo = nullptr;
	FGpuAttrib m_Attrib;
	int m_Visualization = 0;

	bool m_bPlaying = false;
	bool m_bSoloing = false;

	APatternVis m_PatternVis;
	FModuleVisFrame m_FrameVis;

	mutable FArrayPOD<LChannelVisInfo> m_ChannelVisInfo;
};
