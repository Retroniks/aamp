// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUILevelControl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUILevelControl : public FGUIElement
{
	F_CLASS_DECLARE(FGUILevelControl, FGUIElement);

public:
	FGUILevelControl();

	void			OnCreate(FGUIRoot* pRoot);
	void			OnPaint(FCanvas* pCanvas);

	void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = FMax(MaxValue, 1); }
	void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

	int16			GetMaxValue()												const	{ return m_MaxValue; }
	int16			GetCurValue()												const	{ return m_CurValue; }

protected:
	bool			OnMouseClick(const FInputState&, int);
	bool			OnMouseRelease(const FInputState&, int);
	bool			OnMouseMove(const FInputState&);

private:
	int16			m_MaxValue;
	int16			m_CurValue;

	uint8			m_ButtonStatus;
	FString			m_Text;

	FGUISkinPart	m_SkinPart;
};
