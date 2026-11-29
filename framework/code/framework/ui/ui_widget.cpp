// ----------------------------------------------------------------
// File: ui_widget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui_widget.h"
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	FArrangedWidget
// Description:	N/A
// ----------------------------------------------------------------
FArrangedWidget::FArrangedWidget(FWidget* pWidget) : m_pWidget(pWidget), m_bRearrange(true)
{
}

// ----------------------------------------------------------------
// Function:	~FArrangedWidget
// Description:	N/A
// ----------------------------------------------------------------
FArrangedWidget::~FArrangedWidget()
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FArrangedWidget::Clear()
{
	m_Children.Clear();
}

// ----------------------------------------------------------------
// Function:	ArrangeRoot
// Description:	N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeRoot(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect)
{
	if (m_bRearrange || Rect != m_Rect)
	{
		Root->m_PreviousArranged = *this;

		Clear();

		m_Rect = Rect;
		m_bRearrange = false;

		Root->Arrange(pStyleSheet, pTextProcessor);

		// Repaint if the arranged widget has changed
		if (*this != Root->m_PreviousArranged)
			Root->GetUserInterface()->RepaintRect(Rect);

		Root->m_PreviousArranged.Clear();
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeChild
// Description:	N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeChild(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect)
{
	F_ASSERT(Child != nullptr && Child->GetThis() != nullptr && Child->GetUserInterface() != nullptr);

	if (Child->IsHidden())
		return;

	const FCanvasRect AlignedRect = Child->Align(pStyleSheet, pTextProcessor, Rect);
	if (GetLayoutRect(pStyleSheet).Overlaps(AlignedRect))
	{
		m_Children.PushBack(Child);

		FArrangedWidget& rArrangedChild = Child->m_Arranged;

		const bool bRearrange = rArrangedChild.m_bRearrange || rArrangedChild.m_Rect != AlignedRect;
		if (bRearrange)
		{
			Child->m_PreviousArranged = rArrangedChild;

			rArrangedChild.m_Rect = AlignedRect;
			rArrangedChild.m_Children.Clear();
			rArrangedChild.m_bRearrange = false;

			Child->Arrange(pStyleSheet, pTextProcessor);

			// Repaint if the arranged widget has changed
			if (rArrangedChild != Child->m_PreviousArranged)
				Child->GetUserInterface()->RepaintRect(AlignedRect);

			Child->m_PreviousArranged.Clear();
		}
	}
}

// ----------------------------------------------------------------
// Function:	Repaint
// Description:	N/A
// ----------------------------------------------------------------
void FArrangedWidget::Repaint() const
{
	m_pWidget->GetUserInterface()->RepaintRect(m_Rect);
}

// ----------------------------------------------------------------
// Function:	Rearrange
// Description:	N/A
// ----------------------------------------------------------------
void FArrangedWidget::Rearrange()
{
	m_bRearrange = true;

	// A hidden parent takes no space, so nothing above it depends on its children
	const FSharedPtr<FWidget> Parent = m_pWidget->GetParent();
	if (Parent == nullptr || Parent->IsHidden())
		return;

	if (Parent->m_Arranged.m_bRearrange)
		Parent->m_Arranged.Rearrange();
	else
		Parent->Rearrange(false);
}

// ----------------------------------------------------------------
// Function:	GetLayoutRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FArrangedWidget::GetLayoutRect(const FStyleSheet* pStyleSheet) const
{
	return m_pWidget->GetContentRect(pStyleSheet, m_Rect);
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	N/A
// ----------------------------------------------------------------
bool FArrangedWidget::operator != (const FArrangedWidget& Other) const
{
	return m_pWidget != Other.m_pWidget || m_Rect != Other.m_Rect || m_Children != Other.m_Children;
}

// ----------------------------------------------------------------
// Function:	FindChild
// Description:	N/A
// ----------------------------------------------------------------
bool FArrangedWidget::FindChild(const FWidget* pWidget) const
{
	if (m_pWidget == pWidget)
		return true;

	const int nChildren = m_Children.GetNum();
	for (int i = 0; i < nChildren; i++)
	{
		if (GetChild(i)->GetArranged().FindChild(pWidget))
			return true;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FWidget
// Description:	N/A
// ----------------------------------------------------------------
FWidget::FWidget() : m_Arranged(this), m_PreviousArranged(nullptr), m_pUserInterface(nullptr)
{
}

// ----------------------------------------------------------------
// Function:	~FWidget
// Description:	N/A
// ----------------------------------------------------------------
FWidget::~FWidget()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::Construct()
{
	SetStyle(FString(GetClassName()));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FWidget::Setup(const FPropertyMapStringKey& Properties)
{
	const char* ppFlagStrings[] = { "update", "updateinfocus", "noclip", "nonewlayer", "saveusersettings", "hidden", "disabled", nullptr };
	Properties.ParseFlags("Flags", ppFlagStrings, m_Flags);

	m_Name = Properties.ReturnPropertyValue<FString>("Name", "");

	FString Style;
	if (Properties.GetPropertyValue("Style", Style))
		m_DefaultStyleName = Style;

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	if (Style.m_BrushName.IsValidKey())
		pStyleSheet->PaintBrush(pCanvas, Style.m_BrushName, Rect);
}

// ----------------------------------------------------------------
// Function:	OnHitTest
// Description:	N/A
// ----------------------------------------------------------------
bool FWidget::OnHitTest(const ivec2& Position) const
{
	return GetArranged().GetRect().Overlaps(Position);
}

// ----------------------------------------------------------------
// Function:	OnFocus
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::OnFocus()
{
	if (m_FocusEvent.IsSet())
		InvokeEvent(m_FocusEvent, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	OnFocusLost
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::OnFocusLost(const FSharedPtr<FWidget>& /*FocusedWidget*/)
{
	if (m_FocusLostEvent.IsSet())
		InvokeEvent(m_FocusLostEvent, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description:	N/A
// ----------------------------------------------------------------
const FStyle& FWidget::GetStyle(const FStyleSheet* pStyleSheet) const
{
	return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description:	N/A
// ----------------------------------------------------------------
bool FWidget::InvokeEvent(const FStringHash& EventName)
{
	return InvokeEvent(EventName, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description:	N/A
// ----------------------------------------------------------------
bool FWidget::InvokeEvent(const FStringHash& EventName, FWidgetEvent* pEvent)
{
	F_ASSERT(pEvent != nullptr);

	FSharedPtr<FWidgetEvent> Event(pEvent);

	if (EventName.IsSet())
	{
		Event->SetName(EventName);
		Event->SetSource(GetThis());

		return m_pUserInterface->InvokeEvent(GetThis(), Event);
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description:	N/A
// ----------------------------------------------------------------
bool FWidget::FindParent(const FWidget* pWidget) const
{
	if (this == pWidget)
		return true;

	const auto Parent = GetParent();
	if (Parent)
		return Parent->FindParent(pWidget);

	return false;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::FindParent(const FStringHash& Name) const
{
	if (m_Name == Name)
		return GetThis();

	const auto Parent = GetParent();
	if (Parent)
		return Parent->FindParent(Name);

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	SetStyle
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::SetStyle(const FHashKey& Style)
{
	if (Style != m_DefaultStyleName)
	{
		m_DefaultStyleName = Style;
		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetHidden
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::SetHidden(bool bHidden)
{
	const bool bWasHidden = IsHidden();

	if (bHidden)
		m_Flags.Add(FLAG_HIDDEN);
	else
		m_Flags.Remove(FLAG_HIDDEN);

	if (IsHidden() != bWasHidden)
		Rearrange();
}

// ----------------------------------------------------------------
// Function:	SetDisabled
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::SetDisabled(bool bDisabled)
{
	if (IsDisabled() != bDisabled)
	{
		m_Flags.Set(FLAG_DISABLED, bDisabled);
		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	SetParent
// Description:	N/A
// ----------------------------------------------------------------
void FWidget::SetParent(FWidget* pWidget)
{
	F_ASSERT(pWidget->GetThis() != nullptr);
	m_Parent = pWidget->GetThisWeak();
}

// ----------------------------------------------------------------
// Function:	GetMargin
// Description:	N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetMargin(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Margin;
}

// ----------------------------------------------------------------
// Function:	GetBorder
// Description:	N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetBorder(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Border;
}

// ----------------------------------------------------------------
// Function:	GetPadding
// Description:	N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetPadding(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Padding;
}

// ----------------------------------------------------------------
// Function:	GetWidgetProperties
// Description:	N/A
// ----------------------------------------------------------------
const FPropertyMapHashKey& FWidget::GetWidgetProperties(const FStyleSheet* pStyleSheet) const
{
	return pStyleSheet->GetWidgetProperties(m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	GetArranged
// Description:	N/A
// ----------------------------------------------------------------
FArrangedWidget& FWidget::GetArranged()
{
	return m_Arranged;
}

// ----------------------------------------------------------------
// Function:	GetArranged
// Description:	N/A
// ----------------------------------------------------------------
const FArrangedWidget& FWidget::GetArranged() const
{
	return m_Arranged;
}

// ----------------------------------------------------------------
// Function:	GetDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWidget::GetDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize, bool bCalculateHorizontal, bool bCalculateVertical) const
{
	F_ASSERT_MSG(bCalculateHorizontal || bCalculateVertical, "Nonsense");

	if (m_Flags.IsSet(FLAG_HIDDEN))
		return ivec2(0, 0);

	const FStyle& Style = GetStyle(pStyleSheet);

	ivec2 Size(0, 0);

	if ((Style.m_FixedWidth <= 0 && bCalculateHorizontal) || (Style.m_FixedHeight <= 0 && bCalculateVertical))
	{
		ivec2 LayoutSizeReal = LayoutSize;
		LayoutSizeReal -= GetMargin(pStyleSheet);
		LayoutSizeReal.x = FMin(LayoutSizeReal.x, Style.m_MaxWidth);
		LayoutSizeReal.y = FMin(LayoutSizeReal.y, Style.m_MaxHeight);
		const FCanvasRect InsideBorder = FCanvasRect::SizeConstruct(LayoutSizeReal) - Style.m_Border;

		Size = CalculateDesiredSize(pStyleSheet, pTextProcessor, InsideBorder.GetDimensions());
		Size += GetPadding(pStyleSheet);
		Size += Style.m_Border;
	}
	if (Style.m_FixedWidth > 0)
		Size.x = Style.m_FixedWidth;
	if (Style.m_FixedHeight > 0)
		Size.y = Style.m_FixedHeight;

	Size.x = FClamp(Size.x, Style.m_MinWidth, Style.m_MaxWidth);
	Size.y = FClamp(Size.y, Style.m_MinHeight, Style.m_MaxHeight);
	Size += GetMargin(pStyleSheet);

	return Size;
}

// ----------------------------------------------------------------
// Function:	GetContentRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FWidget::GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Rect - Style.m_Border - Style.m_Padding;
}

// ----------------------------------------------------------------
// Function:	New
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::New(const FStringHash& ClassName)
{
	F_ASSERT(GetThis() != nullptr && GetUserInterface() != nullptr);

	FSharedPtr<FWidget> Widget = FClassFactory::Create(ClassName);
	Widget->m_pUserInterface = GetUserInterface();
	Widget->m_Parent = GetThis();
	Widget->Construct();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	New
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::New(const FStringHash& ClassName, FUserInterface* pUserInterface)
{
	F_ASSERT(pUserInterface != nullptr);

	FSharedPtr<FWidget> Widget = FClassFactory::Create(ClassName);
	Widget->m_pUserInterface = pUserInterface;
	Widget->Construct();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWidget::CalculateDesiredSize(const FStyleSheet*, FTextProcessor*, const ivec2& /*LayoutSize*/) const
{
	F_ASSERT(false);
	return ivec2(0, 0);
}

// ----------------------------------------------------------------
// Function:	Align
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FWidget::Align(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect)
{
	const FStyle& Style = GetStyle(pStyleSheet);
	FCanvasRect Rect;

	switch (Style.m_SizeRule)
	{
	case FStyle::SIZERULE_AUTO:
		Rect = FCanvasRect::SizeConstruct( GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions()) );
		Rect.Align(LayoutRect, Style.m_HorizontalAlignment, Style.m_VerticalAlignment);
		break;
	case FStyle::SIZERULE_AUTO_VERTICAL:
		Rect = LayoutRect;
		Rect.SetTop(0);
		Rect.SetBottom( GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), false, true).y );
		Rect.Align(LayoutRect, F_RECT_HALIGN_NONE, Style.m_VerticalAlignment);
		break;
	case FStyle::SIZERULE_AUTO_HORIZONTAL:
		Rect = LayoutRect;
		Rect.SetLeft(0);
		Rect.SetRight( GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions(), true, false).x );
		Rect.Align(LayoutRect, Style.m_HorizontalAlignment, F_RECT_VALIGN_NONE);
		break;
	case FStyle::SIZERULE_FILL:
		// Fill the entire layout rect
		Rect = LayoutRect;
		break;
	}

	Rect -= GetMargin(pStyleSheet);

	return Rect;
}

// ----------------------------------------------------------------
// Function:	GetTextColor
// Description:	N/A
// ----------------------------------------------------------------
const FColor32& FWidget::GetTextColor(const FStyleSheet* pStyleSheet) const
{
	return pStyleSheet->GetColor(GetStyle(pStyleSheet).m_TextColor);
}

