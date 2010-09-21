// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/file.h>
#include <framework/base/registryutil.h>
#include "guiutil.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElements
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKUtil::CreateElements(FGTKElement* pRoot, const FRegistry<>& Container)
{
	FString ClassName;

	if (Container.GetValue("ClassName", ClassName))
	{
		FClassSP Class = FClassFactory::Create(ClassName);
		FGTKElementSP Element = Class;

		if (Element.IsValidPtr())
		{
			// Add element
			int iTab = -1;
			Container.GetValue("TabIndex", iTab);

			pRoot->AddElement(Element, iTab);

			// Init
			Element->SetProperties(Container);

			// Recursively
			FRegistry<>::FConstContainerIterator ContainerIt = Container.GetContainerIterator();

			while (ContainerIt)
			{
				CreateElements(Element.GetPtr(), **ContainerIt);
				++ContainerIt;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKUtil::CreateElementsFromFile(FGTKElement* pRoot, const FString& Filename)
{
	FRegistry<> Reg;
	FBlockFileReader Stream(Filename);

	if (FRegistryUtil::LoadText(Stream, Reg))
	{
		CreateElements(pRoot, Reg);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
