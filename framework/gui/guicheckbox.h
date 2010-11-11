// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_CHECKBOX
#define FRAMEWORK_GTK_CHECKBOX

#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/registry.h>
#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKCheckBox : public FGTKElement
{
	F_CLASS_DECLARE(FGTKCheckBox, FGTKElement);

public:
	FGTKCheckBox();

	void			OnCreate(FGTKSystem* pRoot);
	void			OnProperties(const FRegistry<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			SetChecked(bool b)			{ m_bChecked = b;}
	bool			IsChecked()			const	{ return m_bChecked; }

	FSignal1<bool>	Signal_OnChange;

private:
	bool			OnMouseClick(const CMouse&, int Button);

private:
	bool			m_bChecked;
	FString			m_Text;

	FGTKSkinPart	m_SkinPart_Checked;
	FGTKSkinPart	m_SkinPart_Unchecked;
};

#endif
