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
		void DrawValue(CGuiRenderAdapter *, const ivec2 &Position);
		CString GetValue();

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
		m_Value = GetValue();
	}

	// ----------------------------------------------------------------
	// Name:		Draw
	// Description: None
	// ----------------------------------------------------------------
	void CVariantItem::Draw(CGuiRenderAdapter *pRenderAdapter, const CGuiSkin *pSkin, const ivec2 &Position, const ivec2 &Size, bool Selected)
	{
		const CBitmapFont &Font = pSkin->GetFont();

		int Width = m_pOwner->GetListBox()->GetDisplayArea().z;
		int SeparatorX = Width / 3;

		if (Selected)
			pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 255));

		m_pOwner->GetCellImage().DrawTiledH(pRenderAdapter, Position, SeparatorX);
		m_pOwner->GetCellImage().DrawTiledH(pRenderAdapter, Position + ivec2(SeparatorX, 0), Width-SeparatorX);

		if (Selected)
			pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));

		pRenderAdapter->DrawText(Font, Position.x, Position.y + 2, m_Key);
		pRenderAdapter->DrawText(Font, Position.x + SeparatorX + 2, Position.y + 2, m_Value);
	}

	// ----------------------------------------------------------------
	// Name:		DrawValue
	// Description: None
	// ----------------------------------------------------------------
	void CVariantItem::DrawValue(CGuiRenderAdapter *, const ivec2 &Position)
	{

	}

	// ----------------------------------------------------------------
	// Name:		GetValue
	// Description: None
	// ----------------------------------------------------------------
	CString CVariantItem::GetValue()
	{
		const int BufferSize = 512;
		char buf[BufferSize];

		switch (m_pVariant->GetType())
		{
			case CVariant::T_BOOL:
				StringFormat(buf, BufferSize, "%i", m_pVariant->m_BoolValue);
				return buf;
			case CVariant::T_INT32:
				StringFormat(buf, BufferSize, "%i", m_pVariant->m_IntValue);
				return buf;
			case CVariant::T_FLOAT32:
				StringFormat(buf, BufferSize, "%.02f", m_pVariant->m_FloatValue);
				return buf;
			case CVariant::T_VEC2:
				StringFormat(buf, BufferSize, "%.02f, %.02f", m_pVariant->m_Vec2Value[0], m_pVariant->m_Vec2Value[1]);
				return buf;
			case CVariant::T_VEC3:
				StringFormat(buf, BufferSize, "%.02f, %.02f, %.02f", m_pVariant->m_Vec3Value[0], m_pVariant->m_Vec3Value[1], m_pVariant->m_Vec3Value[2]);
				return buf;
			case CVariant::T_VEC4:
				StringFormat(buf, BufferSize, "%.02f, %.02f, %.02f, %.02f", m_pVariant->m_Vec4Value[0], m_pVariant->m_Vec4Value[1], m_pVariant->m_Vec4Value[2], m_pVariant->m_Vec4Value[3]);
				return buf;
			case CVariant::T_STRING:
				Assert(m_pVariant->m_pStringValue != 0x0);
				return m_pVariant->m_pStringValue;
			default:
				DebugBreak();
		}

		return CString();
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
