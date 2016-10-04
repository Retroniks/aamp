// ----------------------------------------------------------------
// File: ui_stacklayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/widget/ui_scrollbar.h>
#include <framework/ui/widget/ui_selectablewidget.h>
#include "ui_stacklayout.h"

F_CLASS_REGISTER(FStackLayout);

// ----------------------------------------------------------------
// Function:	FStackLayout
// Description: N/A
// ----------------------------------------------------------------
FStackLayout::FStackLayout()
{
	m_EventHandler.Register(FSelectableWidget::m_SelectUpEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectUp>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectDownEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectDown>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectFirstEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectFirst>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectLastEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectLast>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectRangeEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectRange>(this));
	m_bSameHeightOptimization = false;
	m_bKeepScrollWindowAtEnd = false;
	m_iScrollTo = -1;
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	m_bSameHeightOptimization = Properties.GetPropertyValue("BSAMEHEIGHTOPTIMIZATION", false);
	m_bKeepScrollWindowAtEnd = Properties.GetPropertyValue("BKEEPSCROLLWINDOWATEND", false);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnUpdate
// Description: N/A
// ----------------------------------------------------------------
void FStackLayout::OnUpdate(const FStepInfo& StepInfo)
{
	m_ScrollBar->OnUpdate(StepInfo);
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FStackLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const int nChildren = m_Children.GetNum();
	const FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);

	if (nChildren > 0)
	{
		if (m_bSameHeightOptimization)
		{
			const int ChildHeight = m_Children[0]->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
			const int nVisible = LayoutRect.GetHeight() / ChildHeight + 2;
			const int StackHeight = nChildren * ChildHeight;

			// Update scrollbar content height
			if (m_ScrollBar)
				m_ScrollBar->SetContentHeight(LayoutRect.GetHeight(), StackHeight, m_bKeepScrollWindowAtEnd);

			// Handle scroll to
			if (m_Children.IsValidIndex(m_iScrollTo) && m_ScrollBar)
				m_ScrollBar->SetWindowPosition(ChildHeight * m_iScrollTo - (m_ScrollBar->GetWindowHeight() - ChildHeight) / 2);

			// Calculate start and end child indices
			const int WindowPosition = m_ScrollBar ? m_ScrollBar->GetWindowPosition() : 0;
			int PositionOffset = -WindowPosition % ChildHeight;
			int iStart = WindowPosition / ChildHeight;

			if (iStart < 0)
			{
				PositionOffset -= iStart * ChildHeight;
				iStart = 0;
			}

			const int iEnd = FMin(nChildren, iStart + nVisible);

			// Arrange children
			for (int i = iStart; i < iEnd; i++)
			{
				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), ChildHeight));
				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);

				m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[i], ChildRect);

				PositionOffset += ChildHeight;
			}
		}
		else
		{
			// Calculate height of all children
			int StackHeight = 0;
			FArrayInplacePOD<int, 128, true> ChildrenHeight;
			ChildrenHeight.SetNum(nChildren);

			for (int i = 0; i < nChildren; i++)
			{
				const int ChildHeight = m_Children[i]->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
				StackHeight += ChildHeight;
				ChildrenHeight[i] = ChildHeight;
			}

			// Update scrollbar content height
			if (m_ScrollBar)
				m_ScrollBar->SetContentHeight(LayoutRect.GetHeight(), StackHeight, m_bKeepScrollWindowAtEnd);

			// Handle scroll to
			if (m_Children.IsValidIndex(m_iScrollTo) && m_ScrollBar)
			{
				int Height = 0;
				int ChildHeight = 0;

				for (int i = 0; i < m_iScrollTo; i++)
				{
					ChildHeight = ChildrenHeight[i];
					Height += ChildHeight;
				}

				m_ScrollBar->SetWindowPosition(Height - (m_ScrollBar->GetWindowHeight() - ChildHeight) / 2);
			}

			// Arrange children
			const int WindowPosition = m_ScrollBar ? m_ScrollBar->GetWindowPosition() : 0;

			for (int ArrangeHeight = 0, i = 0; i < nChildren; i++)
			{
				const int ChildHeight = ChildrenHeight[i];
				const int PositionOffset = ArrangeHeight - WindowPosition;

				ArrangeHeight += ChildHeight;

				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), ChildHeight));
				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);

				m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[i], ChildRect);
			}
		}
	}

	// Reset scroll to
	m_iScrollTo = -1;
}

// ----------------------------------------------------------------
// Function:	OnDragOver
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::OnDragOver(const FInputState& InputState)
{
	if (m_ScrollBar)
	{
		const FArrangedWidget& ArrangedWidget = GetArranged();
		const ivec2 LocalPosition = ArrangedWidget.GetLocalPosition(InputState.GetMousePosition());
		const int Min = ArrangedWidget.GetRect().GetHeight() * 1 / 8;
		const int Max = ArrangedWidget.GetRect().GetHeight() * 7 / 8;
		const fp32 Sensitivity = 0.05f;

		if (LocalPosition.y < Min)
			m_ScrollBar->Scroll( (LocalPosition.y - Min) * Sensitivity );
		else if (LocalPosition.y > Max)
			m_ScrollBar->Scroll( (LocalPosition.y - Max) * Sensitivity );

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseWheel
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::OnMouseWheel(const FInputState& InputState, int Delta)
{
	if (m_ScrollBar)
		return m_ScrollBar->OnMouseWheel(InputState, Delta);

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectUp
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Event_SelectUp(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> CurrentlySelected = Event->GetSource();

	const int nChildren = GetNumChildren();
	for (int iChild = 1; iChild < nChildren; iChild++)
	{
		if (GetChild(iChild) == CurrentlySelected)
		{
			FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(GetChild(iChild - 1));
			if (NewSelected)
			{
				NewSelected->Select(pUI, SelectEvent->GetMode());
				ScrollTo(iChild - 1);
			}

			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectDown
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Event_SelectDown(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> CurrentlySelected = Event->GetSource();

	const int nChildren = GetNumChildren();
	for (int iChild = 0; iChild < nChildren - 1; iChild++)
	{
		if (GetChild(iChild) == CurrentlySelected)
		{
			FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(GetChild(iChild + 1));
			if (NewSelected)
			{
				NewSelected->Select(pUI, SelectEvent->GetMode());
				ScrollTo(iChild + 1);
			}

			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectFirst
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Event_SelectFirst(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	if (GetNumChildren() > 0)
	{
		FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
		FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(GetChild(0));

		if (NewSelected)
		{
			NewSelected->Select(pUI, SelectEvent->GetMode());
			ScrollTo(0);
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectLast
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Event_SelectLast(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	if (GetNumChildren() > 0)
	{
		const int iLast = GetNumChildren() - 1;

		FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
		FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(GetChild(iLast));

		if (NewSelected)
		{
			NewSelected->Select(pUI, SelectEvent->GetMode());
			ScrollTo(iLast);
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectRange
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Event_SelectRange(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> SelectFrom = SelectEvent->GetSelectFrom();
	FSharedPtr<FWidget> SelectTo = SelectEvent->GetSelectTo();

	// Translate pointers to indices
	int iSelectFrom = -1;
	int iSelectTo = -1;

	for (int i = 0; i < m_Children.GetNum() && (iSelectFrom == -1 || iSelectTo == -1); i++)
	{
		if (iSelectFrom == -1 && m_Children[i] == SelectFrom)
			iSelectFrom = i;
		if (iSelectTo == -1 && m_Children[i] == SelectTo)
			iSelectTo = i;
	}

	// If we have two valid indices, select that range
	if (iSelectFrom >= 0 && iSelectTo >= 0 && iSelectFrom != iSelectTo)
	{
		FWidgetSelectMode Mode = F_WIDGET_SELECT_MODE_SET;

		const int Direction = FMath::Sign(iSelectTo - iSelectFrom);
		for (int iSelect = iSelectFrom; iSelect != iSelectTo + Direction; iSelect += Direction)
		{
			FSharedPtr<FSelectableWidget> Selectable = FDynamicCast<FSelectableWidget>(m_Children[iSelect]);
			if (Selectable)
			{
				Selectable->Select(pUI, Mode);
				Mode = F_WIDGET_SELECT_MODE_MULTI;
			}
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ScrollTo
// Description: N/A
// ----------------------------------------------------------------
void FStackLayout::ScrollTo(int iItem)
{
	m_iScrollTo = iItem;

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	ScrollTo
// Description: N/A
// ----------------------------------------------------------------
void FStackLayout::ScrollTo(const FSharedPtr<FWidget>& Widget)
{
	const int iChild = m_Children.Find(Widget);
	if (iChild != F_ARRAY_INVALID_POSITION)
		ScrollTo(iChild);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FStackLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	ivec2 DesiredSize(0, 0);
	ivec2 RemainingLayoutSize = LayoutSize;

	const int nChildren = m_Children.GetNum();
	for (int i = 0; i < nChildren; i++)
	{
		const FWidget* pChild = m_Children[i];
		const ivec2 ChildDesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, RemainingLayoutSize);

		RemainingLayoutSize.y -= ChildDesiredSize.y;
		DesiredSize.x = FMax(DesiredSize.x, ChildDesiredSize.x);
		DesiredSize.y += ChildDesiredSize.y;
	}

	return DesiredSize;
}
