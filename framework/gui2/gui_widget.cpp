// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/propertyutil.h>
#include "gui_widget.h"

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
	FPropertyTreeHashKey PropertyTree;

	if (FPropertyUtil::LoadText(Filename, PropertyTree))
		return CreateFromPropertyTree(PropertyTree);

	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateFromPropertyTree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FWidget::CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree)
{
	FString ClassName;

	if (PropertyTree.GetValue("ClassName", ClassName))
	{
		FSharedPtr<FWidget> Widget = FClassFactory::Create(ClassName);

		if (Widget)
		{
			Widget->Construct(PropertyTree);

			/*
			int iTab = -1;
			PropertyTree.GetValue("TabIndex", iTab);

			// Initiailize
			Element->OnCreate(pRootElement->GetRoot());
			Element->OnProperties(PropertyTree);

			// Add as child
			pRootElement->AddChild(Element, iTab);

			// Recursively
			FPropertyTreeHashKey::LConstContainerIterator ContainerIt = PropertyTree.GetContainerIterator();

			while (ContainerIt)
			{
				CreateFromPropertyTree(Element, **ContainerIt);
				++ContainerIt;
			}
			*/
		}
	}
}
