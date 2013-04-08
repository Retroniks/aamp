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

const char* g_ppFlagNames[] = { "update", "textcenter", "textright", nullptr };

// ----------------------------------------------------------------
// Function:	FArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget::FArrangedWidget()
{
	m_pParent = nullptr;
	m_pUserInterface = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FArrangedWidget
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget::~FArrangedWidget()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::Clear()
{
	for (int i = 0; i < m_Children.GetLength(); i++)
		FDelete m_Children[i];

	m_Widget.Reset();
	m_Children.Clear();
	m_pParent = nullptr;
	m_pUserInterface = nullptr;
}

// ----------------------------------------------------------------
// Function:	ArrangeRoot
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeRoot(FUserInterface* pUserInterface, const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect)
{
	Clear();

	m_Rect = Rect;
	m_Widget = Root;
	m_pUserInterface = pUserInterface;

	Root->OnArrange(pStyleSheet, pTextProcessor, *this);
}

// ----------------------------------------------------------------
// Function:	ArrangeChild
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::ArrangeChild(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect, int Flags)
{
	F_ASSERT(Child != nullptr);

	FCanvasRect AlignedRect = Child->Align(pStyleSheet, pTextProcessor, Rect);

	if (GetLayoutRect(pStyleSheet).Overlaps(AlignedRect))
	{
		//FMemoryAllocatorLinear& rAllocator = m_pUserInterface->GetAllocator();

		//if (m_nChildren >= m_nChildrenCapacity)
		//{
		//	// Allocate room for children
		//	m_nChildrenCapacity = (uint16)FMath::RoundNextPow2(FMax(8, m_nChildren + 1));
		//	FArrangedWidget** ppNewChildren = (FArrangedWidget**)rAllocator.Alloc(m_nChildrenCapacity * sizeof(FArrangedWidget*));
		//	FMemCopy(ppNewChildren, m_ppChildren, m_nChildren * sizeof(FArrangedWidget*));
		//	m_ppChildren = ppNewChildren;
		//}

		FArrangedWidget* pArrangedChild = FNew FArrangedWidget;
		pArrangedChild->m_Rect = AlignedRect;
		pArrangedChild->m_Flags = (LFlags)Flags;
		pArrangedChild->m_Widget = Child;
		pArrangedChild->m_pParent = this;
		pArrangedChild->m_pUserInterface = m_pUserInterface;

		m_Children.PushBack(pArrangedChild);

		Child->OnArrange(pStyleSheet, pTextProcessor, *pArrangedChild);
	}
}

// ----------------------------------------------------------------
// Function:	GetLayoutRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FArrangedWidget::GetLayoutRect(const FStyleSheet* pStyleSheet) const
{
	return m_Widget->GetContentRect(pStyleSheet, m_Rect);
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget* FArrangedWidget::Find(const FSharedPtr<FWidget>& Widget)
{
	if (m_Widget == Widget)
		return this;

	const int nChildren = GetNumChildren();
	for (int i = 0; i < nChildren; i++)
	{
		FArrangedWidget* pArrangedWidget = GetChild(i).Find(Widget);
		if (pArrangedWidget)
			return pArrangedWidget;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
const FArrangedWidget* FArrangedWidget::Find(const FSharedPtr<FWidget>& Widget) const
{
	if (m_Widget == Widget)
		return this;

	const int nChildren = GetNumChildren();
	for (int i = 0; i < nChildren; i++)
	{
		const FArrangedWidget* pArrangedWidget = GetChild(i).Find(Widget);
		if (pArrangedWidget)
			return pArrangedWidget;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
FArrangedWidget* FArrangedWidget::FindParent(const FStringHash& Name)
{
	if (m_Widget->GetName() == Name)
		return this;
	if (m_pParent)
		return m_pParent->FindParent(Name);

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description: N/A
// ----------------------------------------------------------------
bool FArrangedWidget::InvokeEvent(const FStringHash& NameHash, FWidgetEvent* pEvent) const
{
	FSharedPtr<FWidgetEvent> Event;
	if (pEvent)
	{
		Event.Reset(pEvent);
		Event->SetSource(this);
	}

	// Find the first event handler by searching upwards
	const FArrangedWidget* pArrangedWidget = this;
	while (pArrangedWidget)
	{
		FWidgetEventHandler* pEventHandler = pArrangedWidget->m_Widget->GetEventHandler();

		if (pEventHandler && pEventHandler->Invoke(*this, NameHash, Event))
			return true; // Successfully invoked the event

		pArrangedWidget = pArrangedWidget->m_pParent;
	}

#ifdef F_CONFIG_DEBUG
	FTraceMessage("[UI] Unhandled event '%s'\n", NameHash.GetString().GetPtr());
#endif

	return false;
}

// ----------------------------------------------------------------
// Function:	InvalidateRect
// Description: N/A
// ----------------------------------------------------------------
void FArrangedWidget::InvalidateRect() const
{
	m_pUserInterface->InvalidateRect(m_Rect);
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

	SetStyle(GetClassName());
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	Properties.ParseFlags("FLAGS", g_ppFlagNames, m_Flags);

	m_Name = Properties.GetValue<FString>("NAME", "");

	FString StyleName;
	if (Properties.GetValue("STYLE", StyleName))
		m_StyleName = StyleName;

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
// Function:	CreateFromFile
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::CreateFromFile(const FString& Filename)
{
	FPropertyTreeHashKey Properties;

	if (FPropertyUtil::LoadText(Filename, Properties))
		return CreateFromPropertyTree(Properties);

	return FSharedPtr<FWidget>();
}

// ----------------------------------------------------------------
// Function:	CreateFromPropertyTree
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FWidget::CreateFromPropertyTree(const FPropertyTreeHashKey& Properties)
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
	F_ASSERT2(bCalculateHorizontal || bCalculateVertical, "Non-sense");

	const FStyle& Style = GetStyle(pStyleSheet);

	ivec2 Size(0, 0);

	if (Style.m_FixedWidth <= 0 && bCalculateHorizontal || Style.m_FixedHeight <= 0 && bCalculateVertical)
	{
		Size = CalculateDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
		Size += GetPadding(pStyleSheet);
		Size += GetBorder(pStyleSheet);
	}
	if (Style.m_FixedWidth > 0)
		Size.x = Style.m_FixedWidth;
	if (Style.m_FixedHeight > 0)
		Size.y = Style.m_FixedHeight;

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
// Function:	GetStyle
// Description: N/A
// ----------------------------------------------------------------
const FStyle& FWidget::GetStyle(const FStyleSheet* pStyleSheet) const
{
	return m_CachedStyle.Get(pStyleSheet, m_StyleName);
}

// ----------------------------------------------------------------
// Function:	GetContentRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FWidget::GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const
{
	return Rect - GetPadding(pStyleSheet);
}
