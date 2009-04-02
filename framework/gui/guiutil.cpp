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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void CreateElements(CElement* pRoot, const CPropertyContainer &Container)
{
	CString Class;

	if (Container.GetValue("ClassName", Class))
	{
		CRuntimeClass* pRTC = CRuntimeClassFactory::Create(Class);

		if (pRTC)
		{
			CElement *pElement = RTC_Cast<CElement>(pRTC);
			CElementSPtr Element(pElement);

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
				CreateElements(Element.Get(), **ContainerIt);
				++ContainerIt;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateElementsFromFile
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NGui::CreateElementsFromFile(CElement* pRoot, const CString &Filename)
{
	CPropertyFile pf;
	CPropertyContainer pc;
	CBufferedFileReader Stream(Filename);

	if (pf.Load(Stream, pc))
	{
		CreateElements(pRoot, pc);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
