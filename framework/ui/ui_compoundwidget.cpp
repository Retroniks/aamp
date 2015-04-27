// ----------------------------------------------------------------
// File: ui_compoundwidget.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include "ui_compoundwidget.h"

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FCompoundWidget::Construct(const FPropertyTreeStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	// Create children
	{
		for (auto It = Properties.GetIterator(); It; ++It)
		{
			if (It->IsContainer())
			{
				const auto& Container = It->GetContainer();
				auto Widget = FWidget::CreateFromLayout(Container);

				if (Widget)
					AddChildFromProperties(Widget, Container);
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FindChild
// Description: N/A
// ----------------------------------------------------------------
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeStringKey& Properties)
{
	F_ASSERT2(!m_Child, "Only one child allowed");
	m_Child = Widget;
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	if (m_Child)
		rArray.PushBack(m_Child);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeStringKey& Properties)
{
	m_Children.PushBack(Widget);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeStringKey& Properties)
{
	int LayoutSlot;

	if (Properties.GetValue("LAYOUTSLOT", LayoutSlot))
		m_Children[LayoutSlot] = Widget;
	else
		F_ASSERT2(false, "'LAYOUTSLOT' key is missing or is of the wrong type");
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	rArray.Reserve(m_Children.GetLength());

	for (auto It = m_Children.GetIterator(); It; ++It)
		rArray.PushBack(*It);
}
