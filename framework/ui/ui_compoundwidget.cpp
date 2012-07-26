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

	m_Padding = FPropertyUtil::GetMargin(Properties, FHashKey("PADDING"), m_Padding);

	// Create children
	{
		FPropertyTreeHashKey::LConstContainerIterator It = Properties.GetContainerIterator();
		while (It)
		{
			FSharedPtr<FWidget> Widget = FWidget::CreateFromPropertyTree(**It);

			if (Widget)
				AddChildFromProperties(Widget, **It);

			++It;
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FCompoundWidget::FindChild(const FStringHash& Name)
{
	FArray< FSharedPtr<FWidget> > Children;
	
	GetChildren(Children);

	// Search in the array
	for (int i = Children.GetLength(); i--;)
	{
		if (Children[i]->GetName() == Name)
			return Children[i];
	}

	// Nothing found so search recursively
	for (int i = Children.GetLength(); i--;)
	{
		if (Children[i]->IsClass<FCompoundWidget>())
		{
			FSharedPtr<FCompoundWidget> CompundChild = Children[i];

			FSharedPtr<FWidget> Result = CompundChild->FindChild(Name);
			if (Result)
				return Result;
		}
	}

	// Still nothing found
	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FCompoundWidget::GetDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	return LSuperClass::GetDesiredSize(pStyle, LayoutRect) + m_Padding.GetSidesCombined();
}
