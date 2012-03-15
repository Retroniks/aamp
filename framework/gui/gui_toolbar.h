// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_toolbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include "gui_element.h"
#include "gui_skin.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIToolBarEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIToolBarEvent : public FGUIEvent
{
public:
	FGUIToolBarEvent(FGUIElementSP Source, int iButton) : FGUIEvent(Source), m_iButton(iButton) { }

	int m_iButton;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIToolBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIToolBar : public FGUIElement
{
	F_CLASS_DECLARE(FGUIToolBar, FGUIElement);

	struct SButton
	{
		SButton(int iIcon, int Width) : m_iIcon(iIcon), m_Width(Width) { }

		int m_iIcon;
		int m_Width;
	};

	typedef FSignal1<FGUIToolBarEvent> LSignalClick;

public:
	FGUIToolBar();
	~FGUIToolBar();

	void OnCreate(FGUIRoot* pRoot);
	void OnProperties(const FPropertyTreeHashKey& );
	void OnPaint(FCanvas* pCanvas);

	bool OnMouseClick(const FInputState&, int Button);
	bool OnMouseRelease(const FInputState&, int Button);
	void OnMouseLeave(const FInputState&);

	void AddButton(int iIcon, int Width = 32);

	LSignalClick m_Signal_OnClick;

private:
	int GetHotButton(const ivec2& Position);

private:
	int m_Spacing;
	int m_iPushedButton;

	FGUISkinPart m_SkinPart;
	FArray<SButton> m_Buttons;
};
