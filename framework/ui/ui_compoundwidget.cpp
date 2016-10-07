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
bool FCompoundWidget::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	// Create children
	{
		for (auto It = Properties.GetIterator(); It; ++It)
		{
			if (It->IsMap())
			{
				const auto& Map = It->GetMap();
				auto Widget = FWidget::CreateFromLayout(pUI, Map);

				if (Widget)
					AddChildFromProperties(Widget, Map);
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
	for (int i = Children.GetNum(); i--;)
	{
		if (Children[i]->GetName() == Name)
			return Children[i];
	}

	// Nothing found so search recursively
	for (int i = Children.GetNum(); i--;)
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
	return nullptr;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	F_ASSERT2(!m_Child, "Only one child allowed");

	SetChild(Widget);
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

// ----------------------------------------------------------------
// Function:	SetChild
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::SetChild(const FSharedPtr<FWidget>& Widget)
{
	m_Child = Widget;
	m_Child->SetParent(this);

	Rearrange();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	Widget->SetParent(this);
	m_Children.PushBack(Widget);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	int LayoutSlot;

	if (Properties.GetPropertyValue("LAYOUTSLOT", LayoutSlot))
	{
		Widget->SetParent(this);
		m_Children[LayoutSlot] = Widget;
	}
	else
		F_ASSERT2(false, "'LAYOUTSLOT' key is missing or is of the wrong type");

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	rArray.Reserve(m_Children.GetNum());

	for (auto It = m_Children.GetIterator(); It; ++It)
		rArray.PushBack(*It);
}
