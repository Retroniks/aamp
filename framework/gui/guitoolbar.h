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

class CGTK_ToolBarEvent : public CGTK_Event
{
public:
	CGTK_ToolBarEvent(CGTK_ElementSP Source, int iButton) : CGTK_Event(Source), m_iButton(iButton) { }

	int m_iButton;
};

class CGTK_ToolBar : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_ToolBar, CGTK_Element);

	struct SButton
	{
		SButton(int iIcon, int Width) : m_iIcon(iIcon), m_Width(Width) { }

		int m_iIcon;
		int m_Width;
	};

	typedef FSignal1<CGTK_ToolBarEvent> CSignalClick;

public:
	CGTK_ToolBar();
	~CGTK_ToolBar();

	void Initialize();
	void SetProperties(const FRegistry<> &);
	void AddButton(int iIcon, int Width = 32);
	void OnPaint(FCanvas* pCanvas);

	bool OnMouseClick(const CMouse &, int Button);
	bool OnMouseRelease(const CMouse &, int Button);
	void OnMouseLeave(const CMouse &);

	CSignalClick Signal_OnClick;

private:
	int GetHotButton(const ivec2 &Position);

private:
	int m_Spacing;
	int m_iPushedButton;

	CGTK_SkinPart m_SkinPart;
	FArray<SButton> m_Buttons;
};

#endif
