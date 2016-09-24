// ----------------------------------------------------------------
// File: ui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui_widget.h"
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	FArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget::FArrangedWidget(FWidget* pWidget) : m_pWidget(pWidget), m_pUI(nullptr), m_bRearrange(true)
{
}

// ----------------------------------------------------------------
// Function:	~FArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget::~FArrangedWidget()
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::Clear()
{
	m_pUI = nullptr;
	m_Parent.Reset();
	m_Children.Clear();
}

// ----------------------------------------------------------------
// Function:	ArrangeRoot
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeRoot(FUserInterface* pUI, const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect)
{
	if (m_bRearrange || Rect != m_Rect)
	{
		Root->m_PreviousArrangedWidget = *this;

		Clear();

		m_pUI = pUI;
		m_Rect = Rect;

		Root->OnArrange(pStyleSheet, pTextProcessor, *this);

		// Repaint if the arranged widget has changed
		if (*this != Root->m_PreviousArrangedWidget)
			m_pUI->RepaintRect(Rect);

		m_bRearrange = false;
		Root->m_PreviousArrangedWidget.Clear();
	}
}

// ----------------------------------------------------------------
// Function:	ArrangeChild
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeChild(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect)
{
 	F_ASSERT(Child != nullptr);

	const FCanvasRect AlignedRect = Child->Align(pStyleSheet, pTextProcessor, Rect);

	FArrangedWidget& rArrangedChild = Child->m_ArrangedWidget;
	if (rArrangedChild.m_bRearrange || rArrangedChild.m_Rect != AlignedRect || GetLayoutRect(pStyleSheet).Overlaps(AlignedRect))
	{
		Child->m_PreviousArrangedWidget = rArrangedChild;

		rArrangedChild.Clear();
		rArrangedChild.m_pUI = m_pUI;
		rArrangedChild.m_Rect = AlignedRect;
		rArrangedChild.m_Parent = m_pWidget->GetThisWeak();

		m_Children.PushBack(Child);

		Child->OnArrange(pStyleSheet, pTextProcessor, rArrangedChild);

		// Repaint if the arranged widget has changed
		if (rArrangedChild != Child->m_PreviousArrangedWidget)
			m_pUI->RepaintRect(AlignedRect);

		rArrangedChild.m_bRearrange = false;
		Child->m_PreviousArrangedWidget.Clear();
	}
}

// ----------------------------------------------------------------
// Function:	GetLayoutRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FArrangedWidget::GetLayoutRect(const FStyleSheet* pStyleSheet) const
{
	return m_pWidget->GetContentRect(pStyleSheet, m_Rect);
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
bool FArrangedWidget::operator != (const FArrangedWidget& Other) const
{
	return
		m_pUI != Other.m_pUI ||
		m_pWidget != Other.m_pWidget ||
		m_Parent != Other.m_Parent ||
		m_Rect != Other.m_Rect ||
		m_Children != Other.m_Children;
}

// ----------------------------------------------------------------
// Function:	FindChild
// Description: N/A
// ----------------------------------------------------------------
bool FArrangedWidget::FindChild(const FWidget* pWidget) const
{
	if (m_pWidget == pWidget)
		return true;

	const int nChildren = m_Children.GetNum();
	for (int i = 0; i < nChildren; i++)
	{
		if (m_Children[i]->GetArranged().FindChild(pWidget))
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
bool FArrangedWidget::FindParent(const FWidget* pWidget) const
{
	if (m_pWidget == pWidget)
		return true;

	const auto Parent = m_Parent.Lock();
	if (Parent)
		return Parent->GetArranged().FindParent(pWidget);

	return false;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FArrangedWidget::FindParent(const FStringHash& Name) const
{
	if (m_pWidget->GetName() == Name)
		return m_pWidget->GetThis();

	const auto Parent = m_Parent.Lock();
	if (Parent)
		return Parent->GetArranged().FindParent(Name);

	return nullptr;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FWidget
// Description: N/A
// ----------------------------------------------------------------
FWidget::FWidget() : m_ArrangedWidget(this), m_PreviousArrangedWidget(nullptr)
{
}

// ----------------------------------------------------------------
// Function:	~FWidget
// Description: N/A
// ----------------------------------------------------------------
FWidget::~FWidget()
{
}

// ----------------------------------------------------------------
// Function:	ClassConstruct
// Description: N/A
// ----------------------------------------------------------------
void FWidget::ClassConstruct(const FSharedPtr<FClass>& This)
{
	LSuperClass::ClassConstruct(This);

	SetStyle(FString(GetClassName()));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FWidget::Construct(const FPropertyMapStringKey& Properties)
{
	const char* ppFlagStrings[] = { nullptr };
	Properties.ParseFlags("FLAGS", ppFlagStrings, m_Flags);

	m_Name = Properties.GetPropertyValue<FString>("NAME", "");

	FString Style;
	if (Properties.GetPropertyValue("STYLE", Style))
		m_DefaultStyleName = Style;

	return true;
}

// ----------------------------------------------------------------
// Function:	Align
// Description: N/A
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
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	if (Style.m_BrushName != F_HASH32_EMPTYSTRING)
	{
		pStyleSheet->PaintBrush(pCanvas, Style.m_BrushName, Rect);
	}
}

// ----------------------------------------------------------------
// Function:	OnHitTest
// Description: N/A
// ----------------------------------------------------------------
bool FWidget::OnHitTest(const ivec2& Position) const
{
	return GetArranged().GetRect().Overlaps(Position);
}

// ----------------------------------------------------------------
// Function:	OnFocus
// Description: N/A
// ----------------------------------------------------------------
void FWidget::OnFocus()
{
	if (m_FocusEvent)
		InvokeEvent(m_FocusEvent, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	OnFocusLost
// Description: N/A
// ----------------------------------------------------------------
void FWidget::OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget)
{
	if (m_FocusLostEvent)
		InvokeEvent(m_FocusLostEvent, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FWidget::GetStyle(const FStyleSheet* pStyleSheet) const
{
	return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description: N/A
// ----------------------------------------------------------------
bool FWidget::InvokeEvent(const FStringHash& EventName, FWidgetEvent* pEvent)
{
	F_ASSERT(IsArranged());
	return InvokeEvent(GetUserInterface(), EventName, pEvent);
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description: N/A
// ----------------------------------------------------------------
bool FWidget::InvokeEvent(FUserInterface* pUI, const FStringHash& EventName, FWidgetEvent* pEvent)
{
	F_ASSERT(pEvent != nullptr);

	if (EventName != F_HASH32_EMPTYSTRING)
	{
		FSharedPtr<FWidgetEvent> Event(pEvent);
		Event->SetName(EventName);
		Event->SetSource(GetThis());

		return pUI->InvokeEvent(GetThis(), Event);
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Repaint
// Description: N/A
// ----------------------------------------------------------------
void FWidget::Repaint() const
{
	if (IsArranged())
		GetUserInterface()->RepaintRect(m_ArrangedWidget.GetRect());
}

// ----------------------------------------------------------------
// Function:	Rearrange
// Description: N/A
// ----------------------------------------------------------------
void FWidget::Rearrange()
{
	m_ArrangedWidget.Rearrange();

	auto Parent = m_ArrangedWidget.GetParent().Lock();
	if (Parent)
		Parent->Rearrange();

	Repaint();
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	F_ASSERT(false);
	return ivec2(0, 0);
}

// ----------------------------------------------------------------
// Function:	GetDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWidget::GetDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize, bool bCalculateHorizontal, bool bCalculateVertical) const
{
	F_ASSERT2(bCalculateHorizontal || bCalculateVertical, "Nonsense");

	const FStyle& Style = GetStyle(pStyleSheet);

	ivec2 Size(0, 0);

	if (Style.m_FixedWidth <= 0 && bCalculateHorizontal || Style.m_FixedHeight <= 0 && bCalculateVertical)
	{
		ivec2 LayoutSizeReal = LayoutSize;
		LayoutSizeReal -= GetMargin(pStyleSheet);
		LayoutSizeReal.x = FMin(LayoutSizeReal.x, Style.m_MaxWidth);
		LayoutSizeReal.y = FMin(LayoutSizeReal.y, Style.m_MaxHeight);

		Size = CalculateDesiredSize(pStyleSheet, pTextProcessor, LayoutSizeReal);
		Size += GetPadding(pStyleSheet);
		Size += GetBorder(pStyleSheet);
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
// Function:	GetMargin
// Description: N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetMargin(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Margin;
}

// ----------------------------------------------------------------
// Function:	GetBorder
// Description: N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetBorder(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Border;
}

// ----------------------------------------------------------------
// Function:	GetPadding
// Description: N/A
// ----------------------------------------------------------------
const FCanvasMargin& FWidget::GetPadding(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Padding;
}

// ----------------------------------------------------------------
// Function:	GetContentRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FWidget::GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const
{
	return Rect - GetPadding(pStyleSheet);
}

// ----------------------------------------------------------------
// Function:	CreateFromLayoutFile
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::CreateFromLayoutFile(const FString& Filename)
{
	FPropertyMapStringKey Properties;

	if (FPropertyUtil::ParseText(Filename, Properties))
	{
		// Create widgets
		FSharedPtr<FWidget> Widget = CreateFromLayout(Properties);
		return Widget;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	CreateFromLayout
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::CreateFromLayout(const FPropertyMapStringKey& Properties)
{
	FString ClassName;
	FSharedPtr<FWidget> Widget;

	if (Properties.GetPropertyValue("CLASSNAME", ClassName))
	{
		// Create class
		Widget = FClassFactory::Create(ClassName);

		F_ASSERT2(Widget != nullptr, "Failed to create widget class");

		// Construct widget
		if (!Widget->Construct(Properties))
			Widget.Reset(); // Failed
	}

	return Widget;
}

// ----------------------------------------------------------------
// Function:	GetTextColor
// Description: N/A
// ----------------------------------------------------------------
const FColor32& FWidget::GetTextColor(const FStyleSheet* pStyleSheet) const
{
	return pStyleSheet->GetColor(GetStyle(pStyleSheet).m_TextColor);
}

// ----------------------------------------------------------------
// Function:	GetArranged
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget& FWidget::GetArranged()
{
	F_ASSERT(m_ArrangedWidget.IsArranged());
	return m_ArrangedWidget;
}

// ----------------------------------------------------------------
// Function:	GetArranged
// Description: N/A
// ----------------------------------------------------------------
const FArrangedWidget& FWidget::GetArranged() const
{
	F_ASSERT(m_ArrangedWidget.IsArranged());
	return m_ArrangedWidget;
}

// ----------------------------------------------------------------
// Function:	GetUserInterface
// Description: N/A
// ----------------------------------------------------------------
FUserInterface* FWidget::GetUserInterface() const
{
	return GetArranged().GetUserInterface();
}
