// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include "guielement.h"
#include "guiskin.h"

class FGTKToolBarEvent : public FGTKEvent
{
public:
	FGTKToolBarEvent(FGTKElementSP Source, int iButton) : FGTKEvent(Source), m_iButton(iButton) { }

	int m_iButton;
};

class FGTKToolBar : public FGTKElement
{
	F_CLASS_DECLARE(FGTKToolBar, FGTKElement);

	struct SButton
	{
		SButton(int iIcon, int Width) : m_iIcon(iIcon), m_Width(Width) { }

		int m_iIcon;
		int m_Width;
	};

	typedef FSignal1<FGTKToolBarEvent> CSignalClick;

public:
	FGTKToolBar();
	~FGTKToolBar();

	void OnCreate(FGTKRoot* pRoot);
	void OnProperties(const FPropertyTree<>& );
	void OnPaint(FCanvas* pCanvas);

	bool OnMouseClick(const FInputState&, int Button);
	bool OnMouseRelease(const FInputState&, int Button);
	void OnMouseLeave(const FInputState&);

	void AddButton(int iIcon, int Width = 32);

	CSignalClick m_Signal_OnClick;

private:
	int GetHotButton(const ivec2& Position);

private:
	int m_Spacing;
	int m_iPushedButton;

	FGTKSkinPart m_SkinPart;
	FArray<SButton> m_Buttons;
};
