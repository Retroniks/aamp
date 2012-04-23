// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_panel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "gui_widget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPanel : public FWidget
{
	F_CLASS_DECLARE(FPanel, FWidget);

protected:
	// Layout implementation
	FSharedPtr<FWidgetLayout> m_Layout;
};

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

IMPLEMENT_PANEL(FGridPanel, FWidgetGridLayout);
