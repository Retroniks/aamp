// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "gui_compoundwidget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCompoundWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!FWidget::Construct(Properties))
		return false;

	FPropertyTreeHashKey::LConstContainerIterator It = Properties.GetContainerIterator();

	while (It)
	{
		FSharedPtr<FWidget> Widget = FWidget::CreateFromPropertyTree(**It);

		AddChild(Widget, **It);

		++It;
	}

	return true;
}

