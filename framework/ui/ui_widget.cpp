// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "ui_compoundwidget.h"
#include "ui_widget.h"
#include "ui_event.h"

const char* g_SizeRuleEnumStr[] = { "auto", "fill", 0x0 };
const char* g_VerticalAlignmentEnumStr[] = { "top", "center", "bottom", 0x0 };
const char* g_HorizontalAlignmentEnumStr[] = { "left", "center", "right" , 0x0 };
const char* g_ppFlagNames[] = { "update", "textleft", "textcenter", "textright", 0x0 };


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FArrangedWidget::ArrangeRoot(const FUIStyle* pStyle, FMemoryAllocatorLinear& rAllocator, FWidget* pRoot, const FCanvasRect& Rect)
{
	m_Rect = Rect;
	m_pWidget = pRoot;
	m_pParent = 0x0;
	m_Children.Clear();

	pRoot->OnArrange(pStyle, *this, rAllocator);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FArrangedWidget::ArrangeChild(const FUIStyle* pStyle, FMemoryAllocatorLinear& rAllocator, FWidget* pChild, const FCanvasRect& Rect)
{
	F_ASSERT(pChild && pChild->m_This.Lock());

	if (GetLayoutRect().Overlaps(Rect))
	{
		FArrangedWidget* pArrangedChild = rAllocator.New<FArrangedWidget>();

		pArrangedChild->m_Rect = Rect;
		pArrangedChild->m_pWidget = pChild;
		pArrangedChild->m_pParent = this;

		pChild->OnArrange(pStyle, *pArrangedChild, rAllocator);

		m_Children.PushBack(pArrangedChild);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLayoutRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FCanvasRect FArrangedWidget::GetLayoutRect() const
{
	return m_Rect - m_pWidget->SafeCast<FCompoundWidget>()->GetPadding();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Find
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FArrangedWidget* FArrangedWidget::Find(const FSharedPtr<FWidget>& Widget)
{
	if (m_pWidget == Widget)
		return this;

	int nChildren = m_Children.GetLength();
	for (int i = 0; i < nChildren; i++)
	{
		FArrangedWidget* pArrangedWidget = m_Children[i]->Find(Widget);
		if (pArrangedWidget)
			return pArrangedWidget;
	}

	return 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InvokeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FArrangedWidget::InvokeEvent(const FStringHash& NameHash, class FUIEvent* pEvent) const
{
	const FArrangedWidget* pArrangedWidget = this;
	FUIEventDispatcher* pEventDispatcher = 0x0;

	// Find the first event dispatcher by searching upwards
	while (pArrangedWidget && !(pEventDispatcher = pArrangedWidget->m_pWidget->GetEventDispatcher()))
		pArrangedWidget = pArrangedWidget->m_pParent;

	FSharedPtr<FUIEvent> Event(pEvent);

	if (pEventDispatcher)
		pEventDispatcher->Invoke(NameHash, Event);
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
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	Properties.GetValue("FIXEDWIDTH", m_FixedWidth);
	Properties.GetValue("FIXEDHEIGHT", m_FixedHeight);
	Properties.ParseFlags("FLAGS", g_ppFlagNames, m_Flags.GetValueRef());

	m_Name = Properties.GetValue<FString>("NAME", "");
	m_SizeRule = Properties.ParseEnum<LSizeRule>("SIZERULE", g_SizeRuleEnumStr, m_SizeRule);
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_VerticalAlignmentEnumStr, m_VerticalAlignment, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_HorizontalAlignmentEnumStr, m_HorizontalAlignment, F_RECT_HALIGN_LEFT);

	m_Margin = FPropertyUtil::GetMargin(Properties, FHashKey("MARGIN"), m_Margin);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Align
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FCanvasRect FWidget::Align(const FUIStyle* pStyle, FCanvasRect LayoutRect)
{
	FCanvasRect Rect;

	LayoutRect -= m_Margin;

	switch (m_SizeRule)
	{
	case SIZERULE_AUTO:
		Rect = FCanvasRect::SizeConstruct( GetLocalDesiredSize(pStyle, LayoutRect) );
		// Align in relation to layout rect
		Rect.Align(LayoutRect, m_HorizontalAlignment, m_VerticalAlignment);
		break;
	case SIZERULE_FILL:
		// Fill the entire layout rect
		Rect = LayoutRect;
		break;
	}

	return Rect;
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

		F_ASSERT2(Widget != 0x0, "Failed to create widget class");

		// Construct widget
		if (!Widget->Construct(Properties))
			Widget.Reset(); // Failed
	}

	return Widget;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FWidget::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	F_ASSERT(false);
	return ivec2(0, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FWidget::GetDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	ivec2 Size = GetLocalDesiredSize(pStyle, LayoutRect);

	if (m_FixedWidth > 0)
		Size.x = m_FixedWidth;
	if (m_FixedHeight > 0)
		Size.y = m_FixedHeight;

	return Size + m_Margin.GetSidesCombined();
}
