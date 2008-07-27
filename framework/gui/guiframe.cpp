// ----------------------------------------------------------------
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/propertyfile.h>
#include "guiframe.h"

// ----------------------------------------------------------------
// Name:		CreateElements
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiFrame::AddElementsFromPF(const char *pFilename)
{
	CPropertyFile pf;
	CPropertyContainer pc;

	if (pf.ReadText(CBufferedFileReader(pFilename), pc))
	{
		CreateElements(pc, this);
		SetSize(m_pGuiSystem->GetRootElement()->GetSize());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		CreateElements
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiFrame::CreateElements(const CPropertyContainer &Container, CGuiElement *pRootElement)
{
	CString Class;

	if (Container.GetValue("Class", Class))
	{
		void* pClass = CClassFactory::Create(Class);

		if (pClass)
		{
			CGuiElementSPtr Element((CGuiElement*)pClass);

			if (pRootElement)
				pRootElement->AddElement(Element);
			else
				AddElement(Element);

			Element->SetProperties(Container);

			// Recursively
			CPropertyContainer::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

			while (ContainerIt.IsValid())
			{
				CreateElements(**ContainerIt, Element.Get());
				++ContainerIt;
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		AddEventHandler
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiFrame::AddEventHandler(CGuiEventHandler *pHandler)
{
	AddEventHandler(this, pHandler);
}

// ----------------------------------------------------------------
// Name:		AddEventHandler
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiFrame::AddEventHandler(CGuiElement *pElement, CGuiEventHandler *pHandler)
{
	const TArray<CGuiElementSPtr>& ChildElements = pElement->GetElements();

	pElement->SetEventHandler(pHandler);

	for (int i = 0; i < ChildElements.GetSize(); i++)
		AddEventHandler(ChildElements[i].Get(), pHandler);
}

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiFrame::IsPointInside(const ivec2 &p) const
{
	if (m_Elements.HasElements())
		return m_Elements[0]->IsPointInside(p);

	return false;
}
