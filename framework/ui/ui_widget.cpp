// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui_widget.h"
#include "ui_event.h"

const char* g_ppFlagNames[] = { "update", "textcenter", "textright", nullptr };
const char* g_SizeRuleEnumStr[] = { "auto", "fill", nullptr };
const char* g_VerticalAlignmentEnumStr[] = { "top", "center", "bottom", nullptr };
const char* g_HorizontalAlignmentEnumStr[] = { "left", "center", "right" , nullptr };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FArrangedWidget::ArrangeRoot(FUserInterface* pUserInterface, const FStyleSheet* pStyleSheet, FMemoryAllocatorLinear& rAllocator, FWidget* pRoot, const FCanvasRect& Rect)
{
	m_Rect = Rect;
	m_pWidget = pRoot;
	m_pParent = nullptr;
	m_ppChildren = nullptr;
	m_nChildren = m_nChildrenCapacity = 0;
	m_pUserInterface = pUserInterface;

	pRoot->OnArrange(pStyleSheet, *this, rAllocator);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FArrangedWidget::ArrangeChild(const FStyleSheet* pStyleSheet, FMemoryAllocatorLinear& rAllocator, FWidget* pChild, const FCanvasRect& Rect)
{
	F_ASSERT(pChild && pChild->GetThis());

	FCanvasRect AlignedRect = pChild->Align(pStyleSheet, Rect);

	if (GetLayoutRect(pStyleSheet).Overlaps(AlignedRect))
	{
		if (m_nChildren >= m_nChildrenCapacity)
		{
			// Allocate room for children
			m_nChildrenCapacity = (uint16)FRoundNextPow2(FMax(8, m_nChildren + 1));
			FArrangedWidget** ppNewChildren = (FArrangedWidget**)rAllocator.Alloc(m_nChildrenCapacity * sizeof(FArrangedWidget*));
			FMemCopy(ppNewChildren, m_ppChildren, m_nChildren * sizeof(FArrangedWidget*));
			m_ppChildren = ppNewChildren;
		}

		FArrangedWidget* pArrangedChild = rAllocator.New<FArrangedWidget>();
		pArrangedChild->m_Rect = AlignedRect;
		pArrangedChild->m_pWidget = pChild;
		pArrangedChild->m_pParent = this;
		pArrangedChild->m_pUserInterface = m_pUserInterface;

		pChild->OnArrange(pStyleSheet, *pArrangedChild, rAllocator);

		m_ppChildren[m_nChildren++] = pArrangedChild;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLayoutRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FCanvasRect FArrangedWidget::GetLayoutRect(const FStyleSheet* pStyleSheet) const
{
	return m_Rect - m_pWidget->SafeCast<FCompoundWidget>()->GetPadding(pStyleSheet);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Find
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FArrangedWidget* FArrangedWidget::Find(const FSharedPtr<FWidget>& Widget)
{
	if (m_pWidget == Widget)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Find
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FArrangedWidget* FArrangedWidget::Find(const FSharedPtr<FWidget>& Widget) const
{
	if (m_pWidget == Widget)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InvokeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FArrangedWidget::InvokeEvent(const FStringHash& NameHash, class FWidgetEvent* pEvent) const
{
	FSharedPtr<FWidgetEvent> Event;
	if (pEvent)
		Event.Reset(pEvent);

	// Find the first event handler by searching upwards
	const FArrangedWidget* pArrangedWidget = this;
	while (pArrangedWidget)
	{
		FWidgetEventHandler* pEventHandler = pArrangedWidget->m_pWidget->GetEventHandler();

		if (pEventHandler && pEventHandler->Invoke(NameHash, Event))
			return true; // Successfully invoked the event

		pArrangedWidget = pArrangedWidget->m_pParent;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FArrangedWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FArrangedWidget::FArrangedWidget()
{
	m_pWidget = nullptr;
	m_pParent = nullptr;
	m_ppChildren = nullptr;
	m_nChildren = m_nChildrenCapacity = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FWidget::FWidget()
{
	m_FixedWidth = 0;
	m_FixedHeight = 0;
	m_SizeRule = SIZERULE_FILL;
	m_VerticalAlignment = F_RECT_VALIGN_TOP;
	m_HorizontalAlignment = F_RECT_HALIGN_LEFT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FWidget::~FWidget()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClassConstruct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWidget::ClassConstruct(const FSharedPtr<FClass>& This)
{
	LSuperClass::ClassConstruct(This);

	SetStyle(GetClassName());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	Properties.GetValue("FIXEDWIDTH", m_FixedWidth);
	Properties.GetValue("FIXEDHEIGHT", m_FixedHeight);
	Properties.ParseFlags("FLAGS", g_ppFlagNames, m_Flags);

	m_Name = Properties.GetValue<FString>("NAME", "");
	m_SizeRule = Properties.ParseEnum<LSizeRule>("SIZERULE", g_SizeRuleEnumStr, m_SizeRule);
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_VerticalAlignmentEnumStr, m_VerticalAlignment, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_HorizontalAlignmentEnumStr, m_HorizontalAlignment, F_RECT_HALIGN_LEFT);

	FString StyleName;
	if (Properties.GetValue("STYLE", StyleName))
		m_StyleName = StyleName;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Align
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FCanvasRect FWidget::Align(const FStyleSheet* pStyleSheet, FCanvasRect LayoutRect)
{
	FCanvasRect Rect;

	switch (m_SizeRule)
	{
	case SIZERULE_AUTO:
		// TODO: Not sure about this logic
		Rect = FCanvasRect::SizeConstruct( GetDesiredSize(pStyleSheet, LayoutRect) );
		Rect.Align(LayoutRect, m_HorizontalAlignment, m_VerticalAlignment);
		Rect -= GetMargin(pStyleSheet);
		break;
	case SIZERULE_FILL:
		// Fill the entire layout rect
		Rect = LayoutRect;
		Rect -= GetMargin(pStyleSheet);
		break;
	}

	return Rect;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	if (Style.m_BrushName != F_HASH32_EMPTYSTRING)
	{
		pStyleSheet->PaintBrush(pCanvas, Style.m_BrushName, Rect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnHitTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidget::OnHitTest(const FCanvasRect& Rect, const ivec2& Position)
{
	return Rect.Overlaps(Position);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FWidget::CreateFromFile(const FString& Filename)
{
	FPropertyTreeHashKey Properties;

	if (FPropertyUtil::LoadText(Filename, Properties))
		return CreateFromPropertyTree(Properties);

	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateFromPropertyTree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	F_ASSERT(false);
	return ivec2(0, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FWidget::GetDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	ivec2 Size = CalculateDesiredSize(pStyleSheet, LayoutRect);

	Size += GetPadding(pStyleSheet);
	Size += GetBorder(pStyleSheet);

	if (m_FixedWidth > 0)
		Size.x = m_FixedWidth;
	if (m_FixedHeight > 0)
		Size.y = m_FixedHeight;

	Size += GetMargin(pStyleSheet);

	return Size;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMargin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FCanvasMargin& FWidget::GetMargin(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Margin;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBorder
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FCanvasMargin& FWidget::GetBorder(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Border;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPadding
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FCanvasMargin& FWidget::GetPadding(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	return Style.m_Padding;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FStyle& FWidget::GetStyle(const FStyleSheet* pStyleSheet) const
{
	return m_CachedStyle.Get(pStyleSheet, m_StyleName);
}
