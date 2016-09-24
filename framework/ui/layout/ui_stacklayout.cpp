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
	m_EventHandler.Register(FSelectableWidget::m_SelectRangeEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectRange>(this));
	m_bSameHeightOptimization = false;
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FStackLayout::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_bSameHeightOptimization = Properties.GetPropertyValue("BSAMEHEIGHTOPTIMIZATION", false);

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
void FStackLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	const int nChildren = m_Children.GetNum();
	const FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	int StackHeight = 0;
	int ScrollOffset = 0;

	if (nChildren > 0)
	{
		if (m_ScrollBar)
			ScrollOffset = -m_ScrollBar->GetWindowPosition();

		if (m_bSameHeightOptimization)
		{
			const int ChildHeight = m_Children[0]->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
			const int nVisible = LayoutRect.GetHeight() / ChildHeight + 2;

			int PositionOffset = ScrollOffset % ChildHeight;
			int iStart = -ScrollOffset / ChildHeight;

			if (iStart < 0)
			{
				PositionOffset -= iStart * ChildHeight;
				iStart = 0;
			}

			const int iEnd = FMin(nChildren, iStart + nVisible);

			StackHeight = nChildren * ChildHeight;

			for (int i = iStart; i < iEnd; i++)
			{
				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), ChildHeight));
				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);

				rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[i], ChildRect);

				PositionOffset += ChildHeight;
			}
		}
		else
		{
			for (int i = 0; i < nChildren; i++)
			{
				const int ChildHeight = m_Children[i]->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y;
				const int PositionOffset = ScrollOffset + StackHeight;

				StackHeight += ChildHeight;

				FCanvasRect ChildRect = FCanvasRect::SizeConstruct(ivec2(LayoutRect.GetWidth(), ChildHeight));
				ChildRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, PositionOffset);

				rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Children[i], ChildRect);
			}
		}
	}

	// Update scrollbar
	if (m_ScrollBar)
		m_ScrollBar->SetContentHeight(LayoutRect.GetHeight(), StackHeight);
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
				ScrollToItem(NewSelected);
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
				ScrollToItem(NewSelected);
			}

			return true;
		}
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
// Function:	ScrollToItem
// Description: N/A
// ----------------------------------------------------------------
void FStackLayout::ScrollToItem(const FSharedPtr<FWidget>& Item)
{
	/*
	int AccumulatedHeight = 0;

	const int nChildren = GetNumChildren();
	for (int iChild = 0; iChild < nChildren; iChild++)
	{
		FSharedPtr<FWidget> Child = GetChild(iChild);

		const int ChildHeight = Child->GetDesiredSize(pStyleSheet, pTextProcessor, RemainingLayoutSize, false, true).y;
		AccumulatedHeight += ChildHeight;

		if (Child == Item)
		{
			const int WindowPosition = m_ScrollBar->GetWindowPosition();
			const int WindowHeight = m_ScrollBar->GetWindowHeight();

			if (AccumulatedHeight < WindowPosition)
			{
				m_ScrollBar->SetWindowPosition(AccumulatedHeight);
			}
			else if (AccumulatedHeight >= WindowPosition + WindowHeight)
			{
				m_ScrollBar->SetWindowPosition(AccumulatedHeight - WindowHeight);
			}

			return;
		}
	}
	*/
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
