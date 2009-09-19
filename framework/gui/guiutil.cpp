// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/file.h>
#include <framework/base/propertyfile.h>
#include "guiutil.h"

using namespace NFramework;
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void CreateElements(CElement* pRoot, const CPropertyContainer &Container)
{
	CString Class;

	if (Container.GetValue("ClassName", Class))
	{
		CRuntimeClassSP RTC = CRuntimeClassFactory::Create(Class);
		CElementSP Element = RTC_Cast<CElement>(RTC);

		if (Element.IsValidPtr())
		{
			// Add element
			int iTab = -1;
			Container.GetValue("TabIndex", iTab);

			pRoot->AddElement(Element, iTab);

			// Init
			Element->SetProperties(Container);

			// Recursively
			CPropertyContainer::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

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
	CPropertyUtil pf;
	CPropertyContainer pc;
	CBufferedFileReader Stream(Filename);

	if (pf.LoadText(Stream, pc))
	{
		CreateElements(pRoot, pc);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
