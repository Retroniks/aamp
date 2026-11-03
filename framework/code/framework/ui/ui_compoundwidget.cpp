// ----------------------------------------------------------------
// File: ui_compoundwidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	RedirectFocusIfDescendant
// Description:	N/A
// ----------------------------------------------------------------
static void RedirectFocusIfDescendant(FUserInterface* pUI, const FSharedPtr<FWidget>& Owner, const FSharedPtr<FWidget>& Subtree)
{
	const FSharedPtr<FWidget> FocusedWidget = pUI->GetFocusedWidget();
	FSharedPtr<FWidget> Check = FocusedWidget;

	while (Check && Check != Subtree)
		Check = Check->GetParent();

	if (Check)
		pUI->SetFocusedWidget(Owner);
}


// ----------------------------------------------------------------
// Function:	PrintWidgetHierarchy
// Description:	N/A
// ----------------------------------------------------------------
static void PrintWidgetHierarchy(FCompoundWidget* pWidget, int Depth)
{
	FArray<FSharedPtr<FWidget>> Children;
	pWidget->GetChildren(Children);

	for (int i = 0; i < Children.GetNum(); i++)
	{
		const FSharedPtr<FWidget>& Child = Children[i];
		const FStringHash& Name = Child->GetName();

		FString Indent;
		for (int j = 0; j < Depth; j++)
			Indent += "  ";

		if (Name.IsSet())
			FLog::Print("%s%s (%s)\n", Indent.GetPtr(), Child->GetClassName(), Name.GetDebugString());
		else
			FLog::Print("%s%s\n", Indent.GetPtr(), Child->GetClassName());

		if (Child->IsClass<FCompoundWidget>())
		{
			FSharedPtr<FCompoundWidget> CompoundChild = Child;
			PrintWidgetHierarchy(CompoundChild.GetPtr(), Depth + 1);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FCompoundWidget::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	// Create children
	{
		for (auto It = Properties.GetIterator(); It.IsValid(); ++It)
		{
			if (It->IsMap())
			{
				const auto& Map = It->GetMap();
				auto Widget = GetUserInterface()->InstanceLayout(Map);

				if (Widget)
					AddChildFromProperties(Widget, Map);
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FindChild
// Description:	N/A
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

// ----------------------------------------------------------------
// Function:	FindChildChecked
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FCompoundWidget::FindChildChecked(const FStringHash& Name)
{
	FSharedPtr<FWidget> Result = FindChild(Name);

	if (Result == nullptr)
	{
		PrintWidgetHierarchy(this, 0);
		FLog::FatalError("[UI] FindChildChecked: '%s' not found", Name.GetDebugString());
	}

	return Result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& /*Properties*/)
{
	F_ASSERT_MSG(!m_Child, "Only one child allowed");

	SetChild(Widget);
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	if (m_Child)
		rArray.PushBack(m_Child);
}

// ----------------------------------------------------------------
// Function:	SetChild
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetSingle::SetChild(const FSharedPtr<FWidget>& Widget)
{
	if (Widget)
		Widget->SetParent(this);

	m_Child = Widget;

	Rearrange();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& /*Properties*/)
{
	AddChild(Widget);
}

// ----------------------------------------------------------------
// Function:	AddChild
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::AddChild(const FSharedPtr<FWidget>& Widget)
{
	Rearrange();

	Widget->SetParent(this);
	m_Children.PushBack(Widget);
}

// ----------------------------------------------------------------
// Function:	RemoveChild
// Description:	N/A
// ----------------------------------------------------------------
bool FCompoundWidgetLinear::RemoveChild(const FSharedPtr<FWidget>& Widget)
{
	Rearrange();

	// If the focused widget is inside the removed child, redirect focus to this widget
	RedirectFocusIfDescendant(GetUserInterface(), GetThis(), Widget);

	return m_Children.Remove(Widget);
}

// ----------------------------------------------------------------
// Function:	RemoveChild
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::RemoveChild(int iChild)
{
	Rearrange();

	// If the focused widget is inside the removed child, redirect focus to this widget
	RedirectFocusIfDescendant(GetUserInterface(), GetThis(), m_Children[iChild]);

	m_Children.RemoveAt(iChild);
}

// ----------------------------------------------------------------
// Function:	RemoveAllChildren
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::RemoveAllChildren()
{
	Rearrange();

	// If the focused widget is a descendant, redirect focus to this widget
	RedirectFocusIfDescendant(GetUserInterface(), GetThis(), GetThis());

	m_Children.Clear();
}

// ----------------------------------------------------------------
// Function:	SwapChildren
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetLinear::SwapChildren(FArray< FSharedPtr<FWidget> >& rChildren)
{
	Rearrange();

	// If the focused widget is a descendant, redirect focus to this widget
	RedirectFocusIfDescendant(GetUserInterface(), GetThis(), GetThis());

	for (const FSharedPtr<FWidget>& Child : rChildren)
		Child->SetParent(this);

	FSwap(m_Children, rChildren);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	LChildrenMap::LKeyType LayoutSlot;

	if (Properties.GetPropertyValue("LAYOUTSLOT", LayoutSlot))
	{
		Widget->SetParent(this);
		m_Children[LayoutSlot] = Widget;
	}
	else
		F_ASSERT_MSG(false, "'LAYOUTSLOT' key is missing or is of the wrong type");

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FCompoundWidgetMapped::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	rArray.Reserve(m_Children.GetNum());

	for (auto It = m_Children.GetIterator(); It.IsValid(); ++It)
		rArray.PushBack(*It);
}
