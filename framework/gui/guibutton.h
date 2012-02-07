// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"
#include "guievent.h"

class FGUIButton;

typedef FWeakPtr<FGUIButton> CButtonWP;
typedef FSharedPtr<FGUIButton> CButtonSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIButtonLook_Standard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIButtonLook_Standard : public FGUIElementLook
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data);
	ivec2 GetSize() const { return m_SkinPart_ButtonUp.GetSize(); }

	FGUISkinPart m_SkinPart_ButtonUp;
	FGUISkinPart m_SkinPart_ButtonDown;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIButtonLook_Toggle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIButtonLook_Toggle : public FGUIButtonLook_Standard
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	void OnPaint(FCanvas*, FGUISkin*, FGUIElement*, uint32 Data);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIButtonLook_Tab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIButtonLook_Tab : public FGUIButtonLook_Standard
{
public:
	static FGUIElementLook* Create(const FGUISkin*);
	void OnPaint(FCanvas*, FGUISkin*, const ivec2& Position, const ivec2& Size, uint32 Data);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIButtonEvent_Click
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIButtonEvent_Click : public FGUIEvent
{
public:
	FGUIButtonEvent_Click(FGUIElementSP Source, bool bDown) : FGUIEvent(Source), m_bDown(bDown) { }

	bool IsDown() const { return m_bDown; }

private:
	bool m_bDown;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIButton : public FGUIElement
{
	F_CLASS_DECLARE(FGUIButton, FGUIElement);

	typedef FSignal1<FGUIButtonEvent_Click> CSignalClick;

public:
	enum EType
	{
		TYPE_STANDARD,
		TYPE_TOGGLE,
		TYPE_TAB,
		MAX_TYPES
	};

public:
	FGUIButton(EType Type = TYPE_STANDARD);
	virtual ~FGUIButton() { }

	void			OnCreate(FGUIRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			SetText(const FString& Text)	{ m_Text = Text; }
	void			SetDown(bool bDown)				{ m_bDown = bDown; }
	EType			GetType()				const	{ return m_Type; }
	const FString&	GetText()				const	{ return m_Text; }

	CSignalClick	m_Signal_OnClick;

protected:
	void			CreateLook();

	bool			OnMouseClick(const FInputState&, int);
	bool			OnMouseRelease(const FInputState&, int);
	void			OnMouseEnter(const FInputState&);
	void			OnMouseLeave(const FInputState&);

protected:
	bool			m_bDown;
	EType			m_Type;
	FString			m_Text;

	FGUISkinPart	m_SkinPart_ButtonUp;
	FGUISkinPart	m_SkinPart_ButtonDown;
};
