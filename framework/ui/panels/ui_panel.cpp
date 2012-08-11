// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_panel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_style.h>
#include "ui_panel.h"

F_CLASS_REGISTER(FFillPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPanel::Construct(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagTbl[] = { "background", 0x0 };

	if (!LSuperClass::Construct(Properties))
		return false;
	
	Properties.ParseFlags("PANELFLAGS", ppFlagTbl, m_PanelFlags);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPanel::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (m_PanelFlags.IsSet(PANELFLAG_BACKGROUND))
		pStyle->PaintBrush(pCanvas, "PANEL.BACKGROUND", Rect);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFillPanel::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	F_ASSERT2(!m_Child, "Only one child allowed");
	m_Child = Widget;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFillPanel::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	if (m_Child)
	{
		FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();
		rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Child, LayoutRect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetChildren
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFillPanel::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	if (m_Child)
		rArray.PushBack(m_Child);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMapPanel::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	int LayoutSlot;

	if (Properties.GetValue("LAYOUTSLOT", LayoutSlot))
		m_Children[LayoutSlot] = Widget;
	else
		F_ASSERT2(false, "'LAYOUTSLOT' key is missing or is of the wrong type");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetChildren
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMapPanel::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	rArray.Clear();
	rArray.Reserve(m_Children.GetLength());

	for (LChildrenMap::LConstIterator It = m_Children.GetIterator(); It; ++It)
		rArray.PushBack(*It);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FLinearPanel::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	m_Children.PushBack(Widget);
}
