// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stackpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/widgets/ui_scrollbar.h>
#include "ui_stackpanel.h"

F_CLASS_REGISTER(FStackPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStackPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStackPanel::FStackPanel() : m_StackPanelFlags(0)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FStackPanel::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	const char* ppFlagNames[] = { "assume_same_height", 0x0 };

	Properties.ParseFlags("STACKPANELFLAGS", ppFlagNames, m_StackPanelFlags.GetValueRef());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStackPanel::OnUpdate(const FStepInfo& StepInfo)
{
	m_ScrollBar->OnUpdate(StepInfo);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStackPanel::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	const int nChildren = m_Children.GetLength();
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();

	int StackLength = 0;
	int ScrollOffset = 0;

	if (nChildren > 0)
	{
		if (m_ScrollBar)
			ScrollOffset = -m_ScrollBar->GetScrollValue();

		if (m_StackPanelFlags.IsSet(STACKPANELFLAG_ASSUME_SAME_HEIGHT))
		{
			int ChildHeight = m_Children[0]->GetDesiredSize(pStyle, LayoutRect).y;
			int nVisible = LayoutRect.GetHeight() / ChildHeight + 1;

			int PositionOffset = ScrollOffset % ChildHeight;
			int iStart = -ScrollOffset / ChildHeight;

			if (iStart < 0)
			{
				PositionOffset -= iStart * ChildHeight;
				iStart = 0;
			}

			int iEnd = FMin(nChildren, iStart + nVisible);

			StackLength = nChildren * ChildHeight;

			for (int i = iStart; i < iEnd; i++)
			{
				FWidget* pChild = m_Children[i];

				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), ChildHeight));

				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);
				rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);

				PositionOffset += ChildHeight;
			}
		}
		else
		{
			for (int i = 0; i < nChildren; i++)
			{
				FWidget* pChild = m_Children[i];
				ivec2 DesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);

				int PositionOffset = ScrollOffset + StackLength;
				StackLength += DesiredSize.y;

				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), DesiredSize.y));

				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);
				rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);
			}
		}
	}

	// Update scrollbar
	if (m_ScrollBar)
		m_ScrollBar->SetContentHeight(LayoutRect.GetHeight(), StackLength);
}
