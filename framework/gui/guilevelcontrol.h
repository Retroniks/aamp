// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKLevelControl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKLevelControl : public FGTKElement
{
	F_CLASS_DECLARE(FGTKLevelControl, FGTKElement);

public:
	FGTKLevelControl();

	void			OnCreate(FGTKRoot* pRoot);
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

	FGTKSkinPart	m_SkinPart;
};
