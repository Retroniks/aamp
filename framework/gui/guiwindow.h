// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"
#include "guibutton.h"

class FGUIEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIWindowLook_Standard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIWindowLook_Standard : public FGUIElementLook
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data);

	ivec2 m_CaptionOffset;

	FGUISkinPart m_SkinPart_Form;
	FGUISkinPart m_SkinPart_TitleBar;
	FGUISkinPart m_SkinPart_TitleBarActive;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIWindow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIWindow : public FGUIElement
{
	F_CLASS_DECLARE(FGUIWindow, FGUIElement);

	typedef FSignal1<FGUIButtonEvent_Click> CSignalClick;

public:
	enum EState
	{
		STATE_DEFAULT,
		STATE_MOVING,
		STATE_RESIZING
	};

	enum LStyle
	{
		STYLE_CENTERED	= F_BIT(STYLE_EXTENDED_BIT+0),
		STYLE_MOVABLE	= F_BIT(STYLE_EXTENDED_BIT+1),
		STYLE_RESIZABLE	= F_BIT(STYLE_EXTENDED_BIT+2)
	};

public:
	FGUIWindow();
	virtual ~FGUIWindow() { }

	void			OnCreate(FGUIRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			Close();

	void			SetSize(const ivec2&);
	void			SetCaption(const FString& s) { m_Caption = s;}
	int				GetDrawBuffer() const { return m_DrawBuffer; }
	const FString&	GetCaption() const { return m_Caption; }

	CSignalClick	m_Signal_OnClose;

protected:
	void			OnMouseLeave(const FInputState&);
	bool			OnMouseClick(const FInputState&, int);
	bool			OnMouseRelease(const FInputState&, int);
	bool			OnMouseMove(const FInputState&);

	void			CreateDrawBuffer();

private:
	int				m_DrawBuffer;

	EState			m_State;
	ivec2			m_MinSize;
	FString			m_Caption;
};
