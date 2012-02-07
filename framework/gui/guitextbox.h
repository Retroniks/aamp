// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/signal.h>
#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIInputEvent : public FGUIEvent
{
public:
	FGUIInputEvent(FGUIElementSP Source, const FInputEvent& InputEvent) : FGUIEvent(Source), m_InputEvent(InputEvent) { }

	const FInputEvent& GetInputEvent() const { return m_InputEvent; }

private:
	FInputEvent m_InputEvent;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUITextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUITextBox : public FGUIElement
{
	F_CLASS_DECLARE(FGUITextBox, FGUIElement);

	typedef FSignal1<FGUIInputEvent> CSignalType;

public:
	FGUITextBox();

	void			OnCreate(FGUIRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			OnKeyboardType(const FInputState&, const FInputEvent&, const FString& Text);
	void			OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&);
	bool			OnMouseClick(const FInputState&, int Button);
	bool			OnMouseRelease(const FInputState&, int Button);
	bool			OnMouseMove(const FInputState&);

	void			SetText(const FString& Text);
	void			SetTextSize(int TextSize)		{ m_TextSize = TextSize; }
	void			SetReadOnly(bool b)				{ m_bReadOnly = b; }
	void			SetMultiLine(bool b)			{ m_bMultiLine = b; }
	void			SetEmbeddedMode(bool b)			{ m_bEmbeddedMode = b; }
	const FString&	GetText()				const	{ return m_Text; }

	CSignalType		m_Signal_OnKeyboardEvent;

private:
	void			SetCursorPos(int Pos);

private:
	bool			m_bReadOnly;
	bool			m_bMultiLine;
	bool			m_bEmbeddedMode;
	bool			m_bDoSelect;

	int				m_TextSize;
	int				m_CursorPos;
	int				m_SelectionPos;

	FString			m_Text;
	FGUISkinPart	m_SkinPart;
};
