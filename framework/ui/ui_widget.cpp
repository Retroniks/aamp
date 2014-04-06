// ----------------------------------------------------------------
// File: ui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui_widget.h"
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	FArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget::FArrangedWidget()
{
	m_pUI = nullptr;
	m_pParent = nullptr;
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
	for (int i = 0; i < m_Children.GetLength(); i++)
		m_Children[i]->Clear();

	m_pUI = nullptr;
	m_pParent = nullptr;
	m_Widget.Reset();
	m_Children.Clear();
}

// ----------------------------------------------------------------
// Function:	ArrangeRoot
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeRoot(FUserInterface* pUI, const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect)
{
	Clear();

	m_pUI = pUI;
	m_Rect = Rect;
	m_Widget = Root;

	Root->OnArrange(pStyleSheet, pTextProcessor, *this);
}

// ----------------------------------------------------------------
// Function:	ArrangeChild
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeChild(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect)
{
 	F_ASSERT(Child != nullptr);

	FCanvasRect AlignedRect = Child->Align(pStyleSheet, pTextProcessor, Rect);

	if (GetLayoutRect(pStyleSheet).Overlaps(AlignedRect))
	{
		const FSharedPtr<FArrangedWidget>& ArrangedChild = Child->GetArrangedWidget();
		ArrangedChild->Clear();
		ArrangedChild->m_pUI = m_pUI;
		ArrangedChild->m_Rect = AlignedRect;
		ArrangedChild->m_Widget = Child;
		ArrangedChild->m_pParent = this;

		m_Children.PushBack(ArrangedChild);

		Child->OnArrange(pStyleSheet, pTextProcessor, *ArrangedChild);
	}
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description: N/A
// ----------------------------------------------------------------
bool FArrangedWidget::InvokeEvent(const FStringHash& NameHash, FWidgetEvent* pEvent) const
{
	return m_pUI->InvokeEvent(NameHash, GetWidget(), pEvent);
}

// ----------------------------------------------------------------
// Function:	GetLayoutRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FArrangedWidget::GetLayoutRect(const FStyleSheet* pStyleSheet) const
{
	return GetWidget()->GetContentRect(pStyleSheet, m_Rect);
}

// ----------------------------------------------------------------
// Function:	FindArrangedForm
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget* FArrangedWidget::FindArrangedForm(const FSharedPtr<FWidget>& Widget)
{
	if (m_Widget == Widget)
		return this;

	const int nChildren = GetNumChildren();
	for (int i = 0; i < nChildren; i++)
	{
		FArrangedWidget* pArrangedWidget = GetChild(i).FindArrangedForm(Widget);
		if (pArrangedWidget)
			return pArrangedWidget;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FindArrangedForm
// Description: N/A
// ----------------------------------------------------------------
const FArrangedWidget* FArrangedWidget::FindArrangedForm(const FSharedPtr<FWidget>& Widget) const
{
	if (m_Widget == Widget)
		return this;

	const int nChildren = GetNumChildren();
	for (int i = 0; i < nChildren; i++)
	{
		const FArrangedWidget* pArrangedWidget = GetChild(i).FindArrangedForm(Widget);
		if (pArrangedWidget)
			return pArrangedWidget;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
const FArrangedWidget* FArrangedWidget::FindParent(const FStringHash& Name) const
{
	if (GetWidget()->GetName() == Name)
		return this;
	if (m_pParent)
		return m_pParent->FindParent(Name);

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	InvalidateRect
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::InvalidateRect() const
{
	m_pUI->InvalidateRect(m_Rect);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FWidget
// Description: N/A
// ----------------------------------------------------------------
FWidget::FWidget()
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
bool FWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagStrings[] = { nullptr };
	Properties.ParseFlags("FLAGS", ppFlagStrings, m_Flags);

	m_Name = Properties.GetValue<FString>("NAME", "");

	FString Style;
	if (Properties.GetValue("STYLE", Style))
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
bool FWidget::OnHitTest(const FCanvasRect& Rect, const ivec2& Position)
{
	return Rect.Overlaps(Position);
}

// ----------------------------------------------------------------
// Function:	OnFocusChanged
// Description: N/A
// ----------------------------------------------------------------
void FWidget::OnFocusChanged(const FArrangedWidget& ArrangedWidget, bool bHaveFocus)
{
	if (bHaveFocus && m_FocusEvent)
		ArrangedWidget.InvokeEvent(m_FocusEvent, nullptr);
	else if (!bHaveFocus && m_FocusLostEvent)
		ArrangedWidget.InvokeEvent(m_FocusLostEvent, nullptr);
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
bool FWidget::InvokeEvent(FUserInterface* pUI, const FStringHash& NameHash, FWidgetEvent* pEvent)
{
	return pUI->InvokeEvent(NameHash, GetThis(), pEvent);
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
		LayoutSizeReal -= GetPadding(pStyleSheet);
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
	FPropertyTreeHashKey Properties;

	if (FPropertyUtil::ReadText(Filename, Properties))
	{
		// Create widgets
		FSharedPtr<FWidget> Widget = CreateFromLayout(Properties);
		return Widget;
	}

	return FSharedPtr<FWidget>();
}

// ----------------------------------------------------------------
// Function:	CreateFromLayout
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::CreateFromLayout(const FPropertyTreeHashKey& Properties)
{
	FString ClassName;
	FSharedPtr<FWidget> Widget;

	if (Properties.GetValue("CLASSNAME", ClassName))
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
// Function:	GetArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
const FSharedPtr<FArrangedWidget>& FWidget::GetArrangedWidget()
{
	if (m_ArrangedWidget == nullptr)
		m_ArrangedWidget.Reset(new FArrangedWidget);

	return m_ArrangedWidget;
}
