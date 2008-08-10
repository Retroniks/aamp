// ----------------------------------------------------------------
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include "guipropertylist.h"
#include "guilistbox.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiPropertyList);

namespace
{
	// Variant list item
	class CVariantItem : public CGuiListItem
	{
	public:
		CVariantItem(const CString &Key, CVariant *pVariant, CGuiPropertyList *pOwner);

		void Draw(CGuiRenderAdapter *, const CGuiSkin *, const ivec2 &Position, const ivec2 &Size, bool Selected);

	private:
		CString m_Key;
		CString m_Value;
		CVariant* m_pVariant;

		CGuiPropertyList* m_pOwner;
	};

	// ----------------------------------------------------------------
	// Name:		CVariantItem
	// Description: None
	// ----------------------------------------------------------------
	CVariantItem::CVariantItem(const CString &Key, CVariant *pVariant, CGuiPropertyList *pOwner) : m_Key(Key), m_pVariant(pVariant), m_pOwner(pOwner)
	{
		m_Value = pVariant->GetValueAsString();
	}

	// ----------------------------------------------------------------
	// Name:		Draw
	// Description: None
	// ----------------------------------------------------------------
	void CVariantItem::Draw(CGuiRenderAdapter *pRenderAdapter, const CGuiSkin *pSkin, const ivec2 &Position, const ivec2 &Size, bool Selected)
	{
		const CBitmapFont &Font = pSkin->GetFont();

		int SeparatorX = m_pOwner->GetListBox()->GetDisplayArea().z / 2;

		if (Selected)
			pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 255));

		m_pOwner->GetCellImage().DrawTiledH(pRenderAdapter, Position, SeparatorX);
		m_pOwner->GetCellImage().DrawTiledH(pRenderAdapter, Position + ivec2(SeparatorX, 0), SeparatorX);

		if (Selected)
			pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));

		pRenderAdapter->DrawText(Font, Position.x, Position.y + 2, m_Key);
		pRenderAdapter->DrawText(Font, Position.x + SeparatorX + 2, Position.y + 2, m_Value);
	}
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiPropertyList::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("PropertyFile");

	ivec4 CellRect;
	ivec2 CellBorderSize;

	Container.GetValue("Cell", CellRect);
	Container.GetValue("CellBorderSize", CellBorderSize);

	m_CellImage = CGuiSkin::CImage(CellRect, CellBorderSize);

	// Create listbox
	m_ListBox.Reset(new CGuiListBox);
	AddElement(m_ListBox.StaticCast<CGuiElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiPropertyList::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	m_ListBox->SetProperties(p.GetContainer("ListBox"));
	m_ListBox->SetSize(m_Size);
	m_ListBox->SetTileSize(ivec2(m_ListBox->GetSize().x, m_CellImage.GetHeight()));
}

// ----------------------------------------------------------------
// Name:		SetTemplateContainer
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiPropertyList::SetTemplateContainer(const CStringPropertyContainer &TemplateContainer)
{
	m_ListBox->Clear();
	m_PropertyContainer.Clear();

	CStringPropertyContainer::CConstContainerIterator It = TemplateContainer.GetContainerIterator();

	while (It.IsValid())
	{
		CString Type;
		CString Value;

		if (It->GetValue("Type", Type) && It->GetValue("Value", Value))
		{
			CVariant::EType VariantType = CVariant::GetTypeFromString(Type);

			if (VariantType != CVariant::T_UNASSIGNED)
			{
				CVariant *pVariant = new CVariant;
				pVariant->SetValue(CVariant::GetTypeFromString(Type), Value);
				m_PropertyContainer.SetVariant(It.GetKey(), pVariant);

				CGuiListItemSPtr Item(new CVariantItem(It.GetKey(), pVariant, this));
				m_ListBox->AddItem(Item);
			}
		}

		++It;
	}
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiPropertyList::SetSize(const ivec2 &Size)
{
	CGuiElement::SetSize(Size);
	m_ListBox->SetSize(Size);
}
