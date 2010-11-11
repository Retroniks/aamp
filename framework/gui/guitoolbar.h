// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitoolbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_TOOLBAR
#define FRAMEWORK_GTK_TOOLBAR

#include <framework/base/array.h>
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

	void OnCreate(FGTKSystem* pRoot);
	void OnProperties(const FRegistry<>& );
	void OnPaint(FCanvas* pCanvas);

	bool OnMouseClick(const CMouse&, int Button);
	bool OnMouseRelease(const CMouse&, int Button);
	void OnMouseLeave(const CMouse&);

	void AddButton(int iIcon, int Width = 32);

	CSignalClick Signal_OnClick;

private:
	int GetHotButton(const ivec2& Position);

private:
	int m_Spacing;
	int m_iPushedButton;

	FGTKSkinPart m_SkinPart;
	FArray<SButton> m_Buttons;
};

#endif
