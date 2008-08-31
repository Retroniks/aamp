// ----------------------------------------------------------------
// File: guiutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/propertyfile.h>
#include "guiutil.h"

// ----------------------------------------------------------------
// Name:		CreateElementsFromFile
// Description: None
// ----------------------------------------------------------------
static void CreateElements(CGuiElement* pRoot, const CPropertyContainer &Container)
{
	CString Class;

	if (Container.GetValue("Class", Class))
	{
		void* pClass = CClassFactory::Create(Class);

		if (pClass)
		{
			CGuiElementSPtr Element((CGuiElement*)pClass);

			pRoot->AddElement(Element);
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

// ----------------------------------------------------------------
// Name:		CreateElementsFromFile
// Description: None
// ----------------------------------------------------------------
bool NFramework::NGuiUtil::CreateElementsFromFile(CGuiElement* pRoot, const CString &Filename)
{
	CPropertyFile pf;
	CPropertyContainer pc;

	if (pf.ReadText(CBufferedFileReader(Filename), pc))
	{
		CreateElements(pRoot, pc);
		//SetSize(Root->GetSystem()->GetRootElement()->GetSize());

		return true;
	}

	return false;
}
