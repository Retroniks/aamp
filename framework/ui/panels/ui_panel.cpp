// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_panel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "ui_panel.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMapPanel::AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	int LayoutSlot;

	if (Properties.GetValue("LAYOUTSLOT", LayoutSlot))
		m_Children[LayoutSlot] = Widget;
	else
		F_ASSERT2(false, "'LAYOUTSLOT' key is missing or is of the wrong type");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FLinearPanel::AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	m_Children.PushBack(Widget);
}
