// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_compoundwidget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "ui_compoundwidget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FCompoundWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Padding = FPropertyUtil::GetMargin(Properties, FHashKey("PADDING"), FCanvasMargin(0));

	// Create children
	{
		FPropertyTreeHashKey::LConstContainerIterator It = Properties.GetContainerIterator();
		while (It)
		{
			FSharedPtr<FWidget> Widget = FWidget::CreateFromPropertyTree(**It);

			AddChild(Widget, **It);

			++It;
		}
	}

	return true;
}
