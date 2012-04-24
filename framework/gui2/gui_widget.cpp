// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "gui_widget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidget::Construct(const FPropertyTreeHashKey&)
{
	return true;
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
