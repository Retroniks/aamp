// ----------------------------------------------------------------
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include <framework/base/log.h>
#include "guipropertylist.h"
#include "guicheckbox.h"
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
		CVariantItem(const CString &Key, CVariant *pVariant, CGuiPropertyList *pOwner) : m_Key(Key), m_pVariant(pVariant), m_pOwner(pOwner)
		{
		}

		void Draw(const CGuiSkin *pSkin)
		{
			const CBitmapFont &Font = pSkin->GetFont();
			const int SeparatorX = GetSeparatorPosition();
			const int Width = GetDisplayWidth();

			if (m_Selected)
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 255));

			m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, m_Position, SeparatorX);
			m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, m_Position + ivec2(SeparatorX, 0), Width-SeparatorX);

			if (m_Selected)
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));

			m_pRenderAdapter->DrawText(Font, m_Position.x, m_Position.y + 2, m_Key);
		}

		bool OnMouseDown(const ivec2 &MousePosition, int Button)
		{
			SetSelected(true);
			return true;
		}

	protected:
		CString GetValueAsString()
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

		int GetDisplayWidth()		{ return m_pOwner->GetListBox()->GetDisplayArea().z; }
		int GetSeparatorPosition()	{ return GetDisplayWidth() / 2; }

	private:
		CString m_Key;
		CVariant* m_pVariant;
		CGuiPropertyList* m_pOwner;
	};

	// Checkbox variant item
	class CCheckBoxVariantItem : public CVariantItem
	{
	public:
		CCheckBoxVariantItem(const CString &Key, CVariant *pVariant, CGuiPropertyList *pOwner) : CVariantItem(Key, pVariant, pOwner)
		{
		}

		void Initialize(const CGuiSkin *)
		{
			m_CheckBox = TSharedPtr<CGuiCheckBox>(new CGuiCheckBox);
			m_CheckBox->ChangeSignal.Connect(new TMemberFunction1<CCheckBoxVariantItem, bool>(this, &CCheckBoxVariantItem::OnCheckBoxChange));

			AddElement(m_CheckBox.StaticCast<CGuiElement>());
		}

		void Draw(const CGuiSkin *pSkin)
		{
			const ivec2 Offset(1, 1);
			const int SeparatorX = GetSeparatorPosition();

			CVariantItem::Draw(pSkin);

			m_CheckBox->SetPosition(Offset + ivec2(SeparatorX, 0));
		}

		void OnCheckBoxChange(bool b)
		{
			SetSelected(true);
		}

	private:
		TSharedPtr<CGuiCheckBox> m_CheckBox;
	};

	// Textbox variant item
	class CTextBoxVariantItem : public CVariantItem
	{
	public:
		CTextBoxVariantItem(const CString &Key, CVariant *pVariant, CGuiPropertyList *pOwner) : CVariantItem(Key, pVariant, pOwner)
		{
			m_Value = GetValueAsString();
		}

		void Draw(const CGuiSkin *pSkin)
		{
			const CBitmapFont &Font = pSkin->GetFont();
			const int SeparatorX = GetSeparatorPosition();

			CVariantItem::Draw(pSkin);

			m_pRenderAdapter->DrawText(Font, m_Position.x + SeparatorX + 2, m_Position.y + 2, m_Value);
		}

	private:
		CString m_Value;
	};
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
	m_ListBox->GetScrollBar()->SetScrollChange(m_CellImage.GetHeight());
}

// ----------------------------------------------------------------
// Name:		SetTemplateContainer
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiPropertyList::SetTemplateContainer(const CStringPropertyContainer &TemplateContainer)
{
//	m_ListBox->Clear();
//	m_PropertyContainer.Clear();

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
				// Create variant
				CVariant *pVariant = new CVariant;

				m_PropertyContainer.SetVariant(It.GetKey(), pVariant);

				if (!pVariant->SetValue(CVariant::GetTypeFromString(Type), Value))
					CLog::Write("CGuiPropertyList: An error occured when creating variant '%s' with type '%s' and value '%s'\n", It.GetKey().GetPointer(), Type.GetPointer(), Value.GetPointer());

				// Create list item
				CGuiListItemSPtr Item = CreateVariantItem(It.GetKey(), pVariant);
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

// ----------------------------------------------------------------
// Name:		CreateVariantItem
// Description: None
// ----------------------------------------------------------------
CGuiListItemSPtr NFramework::CGuiPropertyList::CreateVariantItem(const CString &Key, CVariant *pVariant)
{
	CVariant::EType Type = pVariant->GetType();

	switch (Type)
	{
		case CVariant::T_BOOL:
			return CGuiListItemSPtr(new CCheckBoxVariantItem(Key, pVariant, this));
		default:
			return CGuiListItemSPtr(new CTextBoxVariantItem(Key, pVariant, this));
	}
}
