// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include "guielement.h"
#include "guibutton.h"
#include "guiskin.h"

class FString;

class FGUIButton;
class FGUIButtonEvent_Click;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIFrameLook_Default
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIFrameEvent_ChangeTab : public FGUIEvent
{
public:
	FGUIFrameEvent_ChangeTab(FGUIElementSP Source, int iTab) : FGUIEvent(Source), m_iTab(iTab) { }

	int m_iTab;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIFrameLook_Default
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIFrameLook_Default : public FGUIElementLook
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	virtual void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data);

private:
	FGUISkinPart m_SkinPart;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIFrameLook_Fold
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIFrameLook_Fold : public FGUIElementLook
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	virtual void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data);

private:
	FGUISkinPart m_SkinPart;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIFrame : public FGUIElement
{
	typedef FSharedPtr<FGUIButton> LButtonSP;
	typedef FSignal1<FGUIFrameEvent_ChangeTab> LSignalOnChangeTab;

	F_CLASS_DECLARE(FGUIFrame, FGUIElement);

public:
	enum LStyle
	{
		STYLE_TAB_ALIGN_RIGHT	= F_BIT(STYLE_EXTENDED_BIT+0),	// Tabs will be aligned to the right instead of left
		STYLE_TAB_OUTSIDE		= F_BIT(STYLE_EXTENDED_BIT+1),	// Tabs will be added to the parent instead of this frame
		STYLE_FOLDABLE			= F_BIT(STYLE_EXTENDED_BIT+2),	// Frame can be fold up and down
		STYLE_UNFOLDED			= F_BIT(STYLE_EXTENDED_BIT+3),	// If currently unfolded
	};

public:
	FGUIFrame();
	~FGUIFrame() { }

	void				OnCreate(FGUIRoot* pRoot);
	void				OnProperties(const FPropertyTree<>& );
	void				OnPaint(FCanvas* pCanvas);

	int 				AddTab(const FString&);
	void 				AddChild(const FGUIElementSP&, int iTab = -1);

	void 				SetActiveTab(int TabIndex);
	void 				SetTabOffset(const ivec2& p)		{ m_TabOffset = p; }
	ivec2				GetInnerSize() const;
	LButtonSP			GetTabButton(int i) const			{ return m_Buttons[i]; }

	LSignalOnChangeTab	m_Signal_OnChangeTab;

private:
	void				CreateLook();
	void 				OnClickTabButton(FGUIButtonEvent_Click);

private:
	bool				m_bFolded;

	int16				m_iActiveTab;
	int16				m_FoldUpHeight;
	int16				m_FoldDownHeight;
	ivec2				m_TabOffset;

	FArray<LButtonSP>	m_Buttons;
	FArray<FGUIElementSP> m_TabFrames;
};
