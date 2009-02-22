// ----------------------------------------------------------------
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include <framework/base/log.h>
#include "guirenderadapter.h"
#include "guipropertylist.h"
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guicheckbox.h"
#include "guitextbox.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

FW_REGISTER_CLASS(CPropertyList);

namespace NFramework { namespace NPropertyList
{
	// Variant list item
	class CVariantItem : public CListViewItem
	{
	public:
		CVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner) : m_Key(Key), m_pVariant(pVariant), m_pOwner(pOwner)
		{
		}

		void Draw()
		{
			const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);
			const int SeparatorX = GetSeparatorPosition();
			const int Width = m_Size.x;

			if (m_bSelected)
			{
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 255));
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), SeparatorX);
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(SeparatorX, 0), Width-SeparatorX);
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
			}
			else
			{
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), SeparatorX);
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(SeparatorX, 0), Width-SeparatorX);
			}

			m_pRenderAdapter->DrawText(Font, ivec2(2, 2), m_Key);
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
					FW_ASSERT(m_pVariant->m_pStringValue != 0x0);
					return m_pVariant->m_pStringValue;
				default:
					FW_BREAKPOINT();
			}

			return CString();
		}

		void OnChildFocusChanged(CFocusEvent Event)
		{
			if (Event.InFocus())
				OnGotFocus();
			else
				OnLostFocus();
		}

		int GetSeparatorPosition()
		{
			return m_Size.x / 2;
		}

	protected:
		CString m_Key;
		CVariant* m_pVariant;
		CPropertyList* m_pOwner;
	};

	// Category
	class CCategoryItem : public CListViewItem
	{
	public:
		CCategoryItem(const CString &Text, CPropertyList *pOwner) : m_Text(Text), m_pOwner(pOwner)
		{
		}

		void Draw()
		{
			const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT_BOLD);

			m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), m_Size.x);
			m_pRenderAdapter->DrawText(Font, ivec2(0, 2), m_Text);
		}

	private:
		CString m_Text;
		CPropertyList* m_pOwner;
	};

	// Checkbox variant item
	class CCheckBoxVariantItem : public CVariantItem
	{
	public:
		CCheckBoxVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner) : CVariantItem(Key, pVariant, pOwner)
		{
		}

		void Initialize()
		{
			bool bChecked = false;

			m_pVariant->GetValue(bChecked);

			m_CheckBox = TSharedPtr<CCheckBox>(new CCheckBox);
			m_CheckBox->ChangeSignal.Connect(new TMemberFunctor1<CCheckBoxVariantItem, bool>(this, &CCheckBoxVariantItem::OnCheckBoxChange));
			m_CheckBox->FocusChangedSignal.Connect(new TMemberFunctor1<CCheckBoxVariantItem, CFocusEvent>(this, &CCheckBoxVariantItem::OnChildFocusChanged));
			m_CheckBox->SetChecked(bChecked);

			AddElement(m_CheckBox.StaticCast<CElement>());
		}

		void Draw()
		{
			const ivec2 Offset(1, 1);
			const int SeparatorX = GetSeparatorPosition();

			m_CheckBox->SetPosition(Offset + ivec2(SeparatorX, 0));

			CVariantItem::Draw();
		}

		void OnCheckBoxChange(bool b)
		{
			AcquireSelection();
			ConfirmSelection();
		}

	private:
		TSharedPtr<CCheckBox> m_CheckBox;
	};

	// Textbox variant item
	class CTextBoxVariantItem : public CVariantItem
	{
	public:
		CTextBoxVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner) : CVariantItem(Key, pVariant, pOwner)
		{
		}

		void Initialize()
		{
			m_TextBox = TSharedPtr<CTextBox>(new CTextBox);
			m_TextBox->SetText(GetValueAsString());
			m_TextBox->SetEmbeddedMode(true);
			m_TextBox->TypeSignal.Connect(new TMemberFunctor1<CTextBoxVariantItem, CTypeEvent>(this, &CTextBoxVariantItem::OnType));
			m_TextBox->FocusChangedSignal.Connect(new TMemberFunctor1<CTextBoxVariantItem, CFocusEvent>(this, &CTextBoxVariantItem::OnChildFocusChanged));

			AddElement(m_TextBox.StaticCast<CElement>());
		}

		void Draw()
		{
			const ivec2 Offset(1, 1);
			const int SeparatorX = GetSeparatorPosition();

			m_TextBox->SetPosition(Offset + ivec2(SeparatorX, 0));
			m_TextBox->SetSize(m_Size);

			CVariantItem::Draw();
		}

		void OnType(CTypeEvent Event)
		{
			AcquireSelection();
			ConfirmSelection();

			if (Event.GetKey() == NInputKit::KEY_ENTER)
			{
				m_pVariant->SetValue(m_pVariant->GetType(), m_TextBox->GetText());
				m_TextBox->SetText(GetValueAsString());
			}
		}

	private:
		TSharedPtr<CTextBox> m_TextBox;
	};
} }

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CPropertyList::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("PropertyFile");

	ivec4 CellRect;
	ivec2 CellBorderSize;

	Container.GetValue("Cell", CellRect);
	Container.GetValue("CellBorderSize", CellBorderSize);

	m_CellImage = CSkin::CImage(CellRect, CellBorderSize);

	// Create listview
	m_ListView.Reset(new CListView);
	AddElement(m_ListView.StaticCast<CElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CPropertyList::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, m_CellImage.GetHeight()));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->GetScrollBar()->SetScrollChange(m_CellImage.GetHeight());
}

// ----------------------------------------------------------------
// Name:		SetTemplateContainer
// Description: None
// ----------------------------------------------------------------
void CPropertyList::SetTemplateContainer(const CStringPropertyContainer &TemplateContainer)
{
	m_ListView->Clear();
	m_PropertyContainer.Clear();

	CStringPropertyContainer::CConstContainerIterator It = TemplateContainer.GetContainerIterator();

	CString Type;
	CString Text;
	CString Key;
	CString Value;

	while (It.IsValid())
	{
		if ((*It)->GetValue("Type", Type))
		{
			if (Type == "category" && (*It)->GetValue("Text", Text))
			{
				CListViewItemSPtr Item(new NPropertyList::CCategoryItem(Text, this));
				m_ListView->AddItem(Item);
			}
			else if ((*It)->GetValue("Key", Key) && (*It)->GetValue("Value", Value))
			{
				CVariant::EType VariantType = CVariant::GetTypeFromString(Type);

				if (VariantType != CVariant::T_UNASSIGNED)
				{
					FW_ASSERT(!m_PropertyContainer.IsVariantKeyUsed(Key));

					// Create variant
					CVariant *pVariant = new CVariant;

					m_PropertyContainer.SetVariant(Key, pVariant);

					if (!pVariant->SetValue(CVariant::GetTypeFromString(Type), Value))
						CLog::Write("CPropertyList: An error occured when creating variant '%s' with type '%s' and value '%s'\n", It.GetKey().GetPointer(), Type.GetPointer(), Value.GetPointer());

					// Create list item
					CListViewItemSPtr Item = CreateVariantItem(Key, pVariant);
					m_ListView->AddItem(Item);
				}
			}
		}

		++It;
	}
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void CPropertyList::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);

	m_ListView->SetSize(m_Size);

	// Resize variant items
	int ItemHeight = m_CellImage.GetHeight();

	for (int i = m_ListView->GetNumItems()-1; i >= 0; i--)
		m_ListView->GetItem(i)->SetSize(ivec2(m_Size.x, ItemHeight));
}

// ----------------------------------------------------------------
// Name:		CreateVariantItem
// Description: None
// ----------------------------------------------------------------
CListViewItemSPtr CPropertyList::CreateVariantItem(const CString &Key, CVariant *pVariant)
{
	CVariant::EType Type = pVariant->GetType();

	switch (Type)
	{
		case CVariant::T_BOOL:
			return CListViewItemSPtr(new NPropertyList::CCheckBoxVariantItem(Key, pVariant, this));
		default:
			return CListViewItemSPtr(new NPropertyList::CTextBoxVariantItem(Key, pVariant, this));
	}
}
