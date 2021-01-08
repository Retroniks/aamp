// ----------------------------------------------------------------
// File: ui_treewidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/widget/ui_selectablewidget.h>
#include <framework/ui/ui.h>
#include <framework/input/inputdrv.h>
#include "ui_treewidget.h"

F_CLASS_REGISTER(FTreeWidget);

// ----------------------------------------------------------------
// Function:	GetWrappedWidget
// Description: N/A
// ----------------------------------------------------------------
static FSharedPtr<FWidget> GetWrappedWidget(const FSharedPtr<FWidget>& Widget)
{
	const auto TreeWidget = FDynamicCast<FTreeWidget>(Widget);
	if (TreeWidget)
		return TreeWidget->GetRootWidget();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidgetState::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	if (m_bExpanded)
		pStyleSheet->PaintBrush(pCanvas, "TREEVIEW.COLLAPSE", Rect);
	else
		pStyleSheet->PaintBrush(pCanvas, "TREEVIEW.EXPAND", Rect);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidgetState::OnMouseClick(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		SetExpanded(!m_bExpanded, true);

		if (!m_bExpanded)
		{
			// Don't keep widgets selected in collapsed position
			m_pTreeWidget->DeselectChildren();
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	SetExpanded
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidgetState::SetExpanded(bool bExpanded, bool bAnimate)
{
	m_bExpanded = bExpanded;
	if (bAnimate)
		m_ChangedTimestamp.Snapshot();

	 Rearrange();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::Construct()
{
	LSuperClass::Construct();

	m_State = New<FTreeWidgetState>();
	m_State->SetTreeWidget(this);

	m_EventHandler.Register(FSelectableWidget::m_SelectUpEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectUp>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectDownEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectDown>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectLeftEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectLeft>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectRightEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectRight>(this));
	m_EventHandler.Register(FSelectableWidget::m_SelectRangeEvent, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SelectRange>(this));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	if (Properties.ReturnPropertyValue<bool>("bExpanded", false))
		SetExpanded(true, false);

	return true;
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect ChildRect;

	const int nChildren = m_Children.GetNum();

	if (m_RootWidget)
	{
		const ivec2 WidgetDesiredSize = m_RootWidget->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());

		// Arrange expand/collapse button
		{
			const FUIBrush& Brush = pStyleSheet->FindBrush("TREEVIEW.COLLAPSE");
			FCanvasRect ButtonRect = FCanvasRect::SizeConstruct(0, LayoutRect.GetTop(), 0, WidgetDesiredSize.y);
			ButtonRect -= m_RootWidget->GetMargin(pStyleSheet);
			ButtonRect.SetLeft(LayoutRect.GetLeft());
			ButtonRect.SetRight(LayoutRect.GetLeft() + Brush.GetWidth());

			if (m_Children.IsNonEmpty())
				m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_State, ButtonRect);

			LayoutRect.TranslateLeft(ButtonRect.GetWidth());
		}

		// Arrange widget
		{
			ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), WidgetDesiredSize.y);
			ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_RootWidget, ChildRect);
		}
	}

	// Arrange children
	if (ChildRect.GetHeight() < LayoutRect.GetHeight())
	{
		int VerticalOffset = ChildRect.GetHeight();

		for (int i = 0; i < nChildren; i++)
		{
			const FSharedPtr<FWidget>& Child = m_Children[i];
			const ivec2 DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());

			ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), DesiredSize.y);
			ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP, 0, VerticalOffset);
			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, Child, ChildRect);

			VerticalOffset += ChildRect.GetHeight();
		}
	}

	if (GetAnimTime(pStyleSheet) < 1.0f)
		Rearrange();
}

// ----------------------------------------------------------------
// Function:	OnMouseDoubleClick
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::OnMouseDoubleClick(const FInputState& InputState, int Button)
{
	SetExpanded(!IsExpanded(), true);
	return true;
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey&)
{
	if (m_RootWidget)
		AddChild(Widget);
	else
		SetRootWidget(Widget);
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const
{
	rChildren = m_Children;
	if (m_RootWidget)
		rChildren.PushBack(m_RootWidget);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FTreeWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	int Height = 0;

	if (m_RootWidget)
		Height += m_RootWidget->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize).y;

	const bool bCollapsed = m_RootWidget && !m_State->IsExpanded();
	const FTime TimeSinceChange = m_State->GetTimeSinceStateChange();

	if (!bCollapsed || (bCollapsed && TimeSinceChange > 0.0))
	{
		// Measure children
		int ChildrenHeight = 0;
		for (int i = m_Children.GetNum(); i--;)
			ChildrenHeight += m_Children[i]->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize).y;

		// Animate some
		if (pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
		{
			fp32 AnimTime = GetAnimTime(pStyleSheet);

			if (bCollapsed)
				AnimTime = 1.0f - AnimTime;

			Height += int(AnimTime * ChildrenHeight);
		}
		else if (!bCollapsed)
			Height += ChildrenHeight;
	}

	return ivec2(LayoutSize.x, Height);
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::Clear()
{
	m_RootWidget.Reset();
	m_Children.Clear();

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	AddChild
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::AddChild(const FSharedPtr<FWidget>& Widget)
{
	Widget->SetParent(this);
	m_Children.PushBack(Widget);

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	ExpandTo
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::ExpandTo(const FSharedPtr<FWidget>& Widget)
{
	for (int i = 0; i < m_Children.GetNum(); i++)
	{
		FSharedPtr<FTreeWidget> ChildTree = FDynamicCast<FTreeWidget>(m_Children[i]);

		if (ChildTree && ChildTree->ExpandTo(Widget))
		{
			SetExpanded(true, false);
			return true;
		}
		else
		{
			FSharedPtr<FWidget> Child = GetWrappedWidget(m_Children[i]);
			if (Child == Widget)
			{
				SetExpanded(true, false);
				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	DeselectChildren
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::DeselectChildren()
{
	for (int i = 0; i < m_Children.GetNum(); i++)
	{
		if (m_Children[i]->IsClass<FTreeWidget>())
		{
			// Child is a subtree, recurse into it
			FTreeWidget* pTreeWidget = FSafeCast<FTreeWidget>(m_Children[i].GetPtr());
			pTreeWidget->DeselectChildren();

			// Deselect this level widget
			FSelectableWidget::Select(pTreeWidget->GetRootWidget(), F_WIDGET_SELECT_MODE_REMOVE);
		}
		else
			FSelectableWidget::Select(m_Children[i], F_WIDGET_SELECT_MODE_REMOVE);
	}
}

// ----------------------------------------------------------------
// Function:	SetRootWidget
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::SetRootWidget(const FSharedPtr<FWidget>& Widget)
{
	m_RootWidget = Widget;
	m_RootWidget->SetParent(this);
}

// ----------------------------------------------------------------
// Function:	GetFlattenedArray
// Description: N/A
// ----------------------------------------------------------------
void FTreeWidget::GetFlattenedArray(FArray< FSharedPtr<FWidget> >& rList)
{
	if (m_RootWidget)
		rList.PushBack(m_RootWidget);

	if (IsExpanded())
	{
		for (int i = 0; i < m_Children.GetNum(); i++)
		{
			if (m_Children[i]->IsClass<FTreeWidget>())
			{
				FTreeWidget* pTreeWidget = FSafeCast<FTreeWidget>(m_Children[i].GetPtr());
				pTreeWidget->GetFlattenedArray(rList);
			}
			else
				rList.PushBack(m_Children[i]);
		}
	}
}

// ----------------------------------------------------------------
// Function:	GetAnimTime
// Description: N/A
// ----------------------------------------------------------------
fp32 FTreeWidget::GetAnimTime(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FTime TimeSinceChange = m_State->GetTimeSinceStateChange();
	return FMath::SinStep(0.0f, Style.m_AnimDuration, (fp32)TimeSinceChange);
}

// ----------------------------------------------------------------
// Function:	Event_SelectUp
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Event_SelectUp(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> CurrentlySelected = Event->GetSource();

	FArrayInplace<FSharedPtr<FWidget>, 128, true> FlattenedList;
	GetFlattenedArray(FlattenedList);

	const int Length = FlattenedList.GetNum();
	for (int i = 1; i < Length; i++)
	{
		if (FlattenedList[i] == CurrentlySelected)
		{
			FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(FlattenedList[i - 1]);
			if (NewSelected)
			{
				NewSelected->Select(SelectEvent->GetMode());
				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectDown
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Event_SelectDown(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> CurrentlySelected = Event->GetSource();

	FArrayInplace<FSharedPtr<FWidget>, 128, true> FlattenedList;
	GetFlattenedArray(FlattenedList);

	const int Length = FlattenedList.GetNum();
	for (int i = 0; i < Length - 1; i++)
	{
		if (FlattenedList[i] == CurrentlySelected)
		{
			FSharedPtr<FSelectableWidget> NewSelected = FDynamicCast<FSelectableWidget>(FlattenedList[i + 1]);
			if (NewSelected)
			{
				NewSelected->Select(SelectEvent->GetMode());
				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_SelectLeft
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Event_SelectLeft(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidget> Parent = Event->GetSource()->GetParent();

	FSharedPtr<FTreeWidget> ParentTreeWidget = FDynamicCast<FTreeWidget>(Parent);
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;

	if (ParentTreeWidget)
	{
		if (ParentTreeWidget->IsExpanded())
		{
			ParentTreeWidget->SetExpanded(false, true);
		}
		else
		{
			FSharedPtr<FWidget> Root;
			if (Parent->IsClass<FTreeWidget>())
				Root = GetWrappedWidget( Parent->GetParent());
			else
				Root = GetWrappedWidget( Parent );

			FSharedPtr<FSelectableWidget> Selectable = FDynamicCast<FSelectableWidget>(Root);
			if (Selectable)
				Selectable->Select(SelectEvent->GetMode());
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_SelectRight
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Event_SelectRight(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidget> Parent = Event->GetSource()->GetParent();

	FSharedPtr<FTreeWidget> ParentTreeWidget = FDynamicCast<FTreeWidget>(Parent);
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;

	if (ParentTreeWidget)
	{
		if (ParentTreeWidget->IsExpanded())
			Event_SelectDown(pUI, Event);
		else
			ParentTreeWidget->SetExpanded(true, true);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_SelectRange
// Description: N/A
// ----------------------------------------------------------------
bool FTreeWidget::Event_SelectRange(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	FSharedPtr<FWidget> SelectFrom = SelectEvent->GetSelectFrom();
	FSharedPtr<FWidget> SelectTo = SelectEvent->GetSelectTo();

	FArray<FSharedPtr<FWidget>> FlatArray;
	GetFlattenedArray(FlatArray);

	// Translate pointers to indices
	int iSelectFrom = -1;
	int iSelectTo = -1;

	for (int i = 0; i < FlatArray.GetNum() && (iSelectFrom == -1 || iSelectTo == -1); i++)
	{
		if (iSelectFrom == -1 && FlatArray[i] == SelectFrom)
			iSelectFrom = i;
		if (iSelectTo == -1 && FlatArray[i] == SelectTo)
			iSelectTo = i;
	}

	// If we have two valid indices, select that range
	if (iSelectFrom >= 0 && iSelectTo >= 0)
	{
		FWidgetSelectMode Mode = F_WIDGET_SELECT_MODE_SET;

		const int iMin = FMin(iSelectFrom, iSelectTo);
		const int iMax = FMax(iSelectFrom, iSelectTo);

		for (int i = iMin; i <= iMax; i++)
		{
			FSharedPtr<FSelectableWidget> Selectable = FDynamicCast<FSelectableWidget>(FlatArray[i]);
			if (Selectable)
			{
				Selectable->Select(Mode);
				Mode = F_WIDGET_SELECT_MODE_TOGGLE;
			}
		}

		return true;
	}

	return false;
}
