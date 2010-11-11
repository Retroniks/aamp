// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_LEVELCONTROL
#define FRAMEWORK_GTK_LEVELCONTROL

#include <framework/base/registry.h>
#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKLevelControl
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKLevelControl : public FGTKElement
{
	F_CLASS_DECLARE(FGTKLevelControl, FGTKElement);

public:
	FGTKLevelControl();

	void			OnCreate(FGTKSystem* pRoot);
	void			OnPaint(FCanvas* pCanvas);

	void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = FMax(MaxValue, 1); }
	void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

	int16			GetMaxValue()												const	{ return m_MaxValue; }
	int16			GetCurValue()												const	{ return m_CurValue; }

protected:
	bool			OnMouseClick(const CMouse&, int);
	bool			OnMouseRelease(const CMouse&, int);
	bool			OnMouseMove(const CMouse&);

private:
	int16			m_MaxValue;
	int16			m_CurValue;

	uint8			m_ButtonStatus;
	FString			m_Text;

	FGTKSkinPart	m_SkinPart;
};

#endif
