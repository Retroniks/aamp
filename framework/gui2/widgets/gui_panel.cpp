// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_panel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/gui2/gui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPanel : public FCompoundWidget
{
	F_CLASS_DECLARE(FPanel, FCompoundWidget);

public:
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, int LayoutSlot);

protected:
	// Layout implementation
	FSharedPtr<FWidgetLayout> m_Layout;
	// Slot to children map
	FMap< int16, FSharedPtr<FWidget> > m_Children;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPanel::AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	int LayoutSlot;

	if (Properties.GetValue("LayoutSlot", LayoutSlot))
		AddChild(Widget, LayoutSlot);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPanel::AddChild(const FSharedPtr<FWidget>& Widget, int LayoutSlot)
{
	m_Children[LayoutSlot] = Widget;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Macro to implement a panel with a specific layout
#define IMPLEMENT_PANEL(PanelClass, LayoutClass)							\
	class PanelClass : public FPanel										\
	{																		\
		F_CLASS_DECLARE(##PanelClass, FPanel);								\
	public:																	\
		PanelClass() { m_Layout = FClassFactory::Create(#LayoutClass); }	\
	};																		\
	F_CLASS_REGISTER(##PanelClass);

IMPLEMENT_PANEL(FGridPanel, FWidgetLayoutGrid);
IMPLEMENT_PANEL(FDockPanel, FWidgetLayoutDock);
