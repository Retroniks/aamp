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
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void CreateElements(CElement* pRoot, const CRegistry &Container)
{
	CString ClassName;

	if (Container.GetValue("ClassName", ClassName))
	{
		CClassSP Class = CClassFactory::Create(ClassName);
		CElementSP Element = RTC_Cast<CElement>(Class);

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

			while (ContainerIt.IsValid())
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
bool NGui::CGuiUtil::CreateElementsFromFile(CElement* pRoot, const CString &Filename)
{
	CRegistryUtil pf;
	CRegistry Reg;
	CBufferedFileReader Stream(Filename);

	if (pf.LoadText(Stream, Reg))
	{
		CreateElements(pRoot, Reg);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
