// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_window.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "gui_root.h"
#include "gui_button.h"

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

	FGUIRect GetCaptionRect(FGUIElement*) const;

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

	typedef FSignal1<FGUIButtonEvent_Click> LSignalClick;

public:
	enum LState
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

	void OnCreate(FGUIRoot* pRoot);
	void OnProperties(const FPropertyTreeHashKey& );
	void OnPaint(FCanvas* pCanvas);

	void Close();

	void SetSize(const ivec2&);
	void SetCaption(const FString& s) { m_Caption = s;}
	int GetDrawBuffer() const { return m_DrawBuffer; }
	const FString& GetCaption() const { return m_Caption; }

	LSignalClick m_Signal_OnClose;

protected:
	void OnMouseLeave(const FInputState&);
	bool OnMouseClick(const FInputState&, int);
	bool OnMouseRelease(const FInputState&, int);
	bool OnMouseMove(const FInputState&);

	void CreateDrawBuffer();

private:
	int m_DrawBuffer;

	LState m_State;
	ivec2 m_MinSize;
	FString m_Caption;
};
