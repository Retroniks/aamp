// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "gui_widget.h"

const char* VerticalAlignmentFlags[] = { "top", "bottom", "stretch" };
const char* HorizontalAlignmentFlags[] = { "left", "right", "stretch" };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FWidget::FWidget()
{
	m_FixedWidth = 0;
	m_FixedHeight = 0;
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
	m_FixedWidth = Properties.GetValue("FIXEDWIDTH", 0);
	m_FixedHeight = Properties.GetValue("FIXEDHEIGHT", 0);

	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", VerticalAlignmentFlags, m_VerticalAlignment, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", HorizontalAlignmentFlags, m_HorizontalAlignment, F_RECT_HALIGN_LEFT);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnHitTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FCanvasRect FWidget::Align(const FCanvasRect& LayoutRect)
{
	FCanvasRect Rect = FCanvasRect::SizeConstruct( GetPreferredSize(LayoutRect.GetDimensions()) );

	Rect.Align(LayoutRect, m_HorizontalAlignment, m_VerticalAlignment);

	return LayoutRect;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnHitTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidget::OnHitTest(const ivec2& LocalPosition)
{
	return true;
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

	if (Properties.GetValue("ClassName", ClassName))
	{
		Widget = FClassFactory::Create(ClassName);

		if (Widget)
		{
			Widget->Construct(Properties);

			/*
			int iTab = -1;
			Properties.GetValue("TabIndex", iTab);

			// Initiailize
			Element->OnCreate(pRootElement->GetRoot());
			Element->OnProperties(Properties);

			// Add as child
			pRootElement->AddChild(Element, iTab);

			// Recursively
			FPropertyTreeHashKey::LConstContainerIterator ContainerIt = Properties.GetContainerIterator();

			while (ContainerIt)
			{
				CreateFromPropertyTree(Element, **ContainerIt);
				++ContainerIt;
			}
			*/
		}
	}

	return Widget;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPreferredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FWidget::GetPreferredSize(const ivec2& LayoutSize) const
{
	return ivec2(
		m_FixedWidth > 0 ? m_FixedWidth : LayoutSize.x,
		m_FixedHeight > 0 ? m_FixedHeight : LayoutSize.y
	);
}
