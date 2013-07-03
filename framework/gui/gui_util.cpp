// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_util.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/class.h>
#include <framework/base/adt/propertyutil.h>
#include "gui_util.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElements
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIUtil::CreateElements(FGUIElement* pRootElement, const FPropertyTreeHashKey& Properties)
{
	FString ClassName;

	if (Properties.GetValue("CLASSNAME", ClassName))
	{
		FGUIElementSP Element = FClassFactory::Create(ClassName);

		if (Element)
		{
			int iTab = -1;
			Properties.GetValue("TABINDEX", iTab);

			// Initiailize
			Element->OnCreate(pRootElement->GetRoot());
			Element->OnProperties(Properties);

			// Add as child
			pRootElement->AddChild(Element, iTab);

			// Recursively
			FPropertyTreeHashKey::LConstContainerIterator ContainerIt = Properties.GetContainerIterator();

			while (ContainerIt)
			{
				CreateElements(Element, **ContainerIt);
				++ContainerIt;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIUtil::CreateElementsFromFile(FGUIElement* pRoot, const FString& Filename)
{
	FPropertyTreeHashKey Properties;
	FBlockFileReader Stream(Filename);

	if (FPropertyUtil::ReadText(Stream, Properties))
	{
		CreateElements(pRoot, Properties);
		//SetSize(Root->GetRoot()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
