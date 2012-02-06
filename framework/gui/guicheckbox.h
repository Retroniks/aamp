// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guicheckbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/signal.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/propertytree.h>
#include "guiroot.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKCheckBox : public FGTKElement
{
	F_CLASS_DECLARE(FGTKCheckBox, FGTKElement);

public:
	FGTKCheckBox();

	void			OnCreate(FGTKRoot* pRoot);
	void			OnProperties(const FPropertyTree<>& );
	void			OnPaint(FCanvas* pCanvas);

	void			SetChecked(bool b)			{ m_bChecked = b;}
	bool			IsChecked()			const	{ return m_bChecked; }

	FSignal1<bool>	m_Signal_OnChange;

private:
	bool			OnMouseClick(const FInputState&, int Button);

private:
	bool			m_bChecked;
	FString			m_Text;

	FGTKSkinPart	m_SkinPart_Checked;
	FGTKSkinPart	m_SkinPart_Unchecked;
};
