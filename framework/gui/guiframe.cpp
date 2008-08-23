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
bool NFramework::CGuiFrame::AddElementsFromPF(const CString &Filename)
{
	CPropertyFile pf;
	CPropertyContainer pc;

	if (pf.ReadText(CBufferedFileReader(Filename), pc))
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
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiFrame::IsPointInside(const ivec2 &p) const
{
	if (m_Elements.IsNotEmpty())
		return m_Elements[0]->IsPointInside(p);

	return false;
}
