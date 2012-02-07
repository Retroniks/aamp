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
// Class:		FGUICheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUICheckBox : public FGUIElement
{
	F_CLASS_DECLARE(FGUICheckBox, FGUIElement);

public:
	FGUICheckBox();

	void			OnCreate(FGUIRoot* pRoot);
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

	FGUISkinPart	m_SkinPart_Checked;
	FGUISkinPart	m_SkinPart_Unchecked;
};
