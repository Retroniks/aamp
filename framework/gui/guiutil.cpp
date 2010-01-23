// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/file.h>
#include <framework/base/registryutil.h>
#include "guiutil.h"

using namespace NFramework;


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void CreateElements(CGTK_Element* pRoot, const CRegistry &Container)
{
	CString ClassName;

	if (Container.GetValue("ClassName", ClassName))
	{
		CClassSP Class = CClassFactory::Create(ClassName);
		CGTK_ElementSP Element = Class;

		if (Element.IsValidPtr())
		{
			// Add element
			int iTab = -1;
			Container.GetValue("TabIndex", iTab);

			pRoot->AddElement(Element, iTab);

			// Init
			Element->SetProperties(Container);

			// Recursively
			CRegistry::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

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
bool CGTK_Util::CreateElementsFromFile(CGTK_Element* pRoot, const CString &Filename)
{
	CRegistry Reg;
	CBlockFileReader Stream(Filename);

	if (CRegistryUtil::LoadText(Stream, Reg))
	{
		CreateElements(pRoot, Reg);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
