// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitextbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/signal.h>
#include <framework/base/adt/property.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKTypeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKTypeEvent : public FGTKEvent
{
public:
	FGTKTypeEvent(FGTKElementSP Source, int Key, int Char) : FGTKEvent(Source), m_Key(Key), m_Char(Char) { }

	int GetKey() const { return m_Key; }
	int GetChar() const { return m_Char; }

private:
	int m_Key;
	int m_Char;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKTextBox : public FGTKElement
{
	F_CLASS_DECLARE(FGTKTextBox, FGTKElement);

	typedef FSignal1<FGTKTypeEvent> CSignalType;

public:
	FGTKTextBox();

	void			OnCreate(FGTKRoot* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			OnFocusGained();
	void			OnFocusLost();

	void			OnKeyboardEvent(const FInputEvent&);
	bool			OnMouseClick(const FInputState&, int Button);
	bool			OnMouseRelease(const FInputState&, int Button);
	bool			OnMouseMove(const FInputState&);

	void			SetText(const FString& Text);
	void			SetTextSize(int TextSize)		{ m_TextSize = TextSize; }
	void			SetReadOnly(bool b)				{ m_bReadOnly = b; }
	void			SetMultiLine(bool b)			{ m_bMultiLine = b; }
	void			SetEmbeddedMode(bool b)			{ m_bEmbeddedMode = b; }
	const FString&	GetText()				const	{ return m_Text; }

	CSignalType		Signal_OnType;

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
	FGTKSkinPart	m_SkinPart;
};
