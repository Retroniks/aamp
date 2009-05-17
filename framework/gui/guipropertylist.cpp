// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/string.h>
#include "guirenderadapter.h"
#include "guipropertylist.h"
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guicheckbox.h"
#include "guitextbox.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CPropertyList);

namespace NFramework { namespace NPropertyList
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CVariantItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CVariantItem : public CListViewItem
	{
		F_RTC_DECLARE(CVariantItem, CListViewItem);

	public:
		CVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner, bool bReadOnly = false)
			: m_Key(Key), m_pVariant(pVariant), m_pOwner(pOwner), m_bReadOnly(bReadOnly)
		{
		}

		void Draw()
		{
			const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);
			const int SeparatorX = GetSeparatorPosition();
			const int Width = m_Size.x;

			if (m_bReadOnly)
			{
				m_pSkin->Draw16x16Icon(m_pRenderAdapter, ivec2(SeparatorX-16, 0), 12);
			}
			if (!m_bReadOnly && IsSelected())
			{
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), SeparatorX);
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 255));
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(SeparatorX, 0), Width-SeparatorX);
				m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
			}
			else
			{
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), SeparatorX);
				m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(SeparatorX, 0), Width-SeparatorX);
			}

			m_pRenderAdapter->DrawText(Font, ivec2(2, 1), m_Key);
		}

	protected:
		CString GetValueAsString()
		{
			CString Value;
			bool bValueOk = m_pVariant->GetValueAsString(Value);
			F_ASSERT(bValueOk);
			return Value;
		}

		void OnVariantChanged()
		{
			CElementSPtr Owner = m_pOwner->GetWeakThis().Lock();
			const CStringPropertyContainer &Container = m_pOwner->GetContainer();

			CPropertyListChangeEvent Event(Owner, &Container, "");
			m_pOwner->OnChangeSignal(Event);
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
		bool m_bReadOnly;
		CString m_Key;
		CVariant* m_pVariant;
		CPropertyList* m_pOwner;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCategoryItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCategoryItem : public CListViewItem
	{
		F_RTC_DECLARE(CCategoryItem, CListViewItem);

	public:
		CCategoryItem(const CString &Text, CPropertyList *pOwner) : m_Text(Text), m_pOwner(pOwner)
		{
		}

		void Draw()
		{
			const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT_BOLD);

			int TextWidth = Font.GetTextWidth(m_Text);
			int TextPos = m_Size.x/2 - TextWidth/2;

			m_pRenderAdapter->SetTexture(m_pSkin->GetBlackTexture());
			m_pRenderAdapter->SetAdditiveColor(m_pSkin->GetPaletteColor(COLOR_SELECTED_OUT_OF_FOCUS));
			m_pRenderAdapter->DrawRect(0, 0, m_Size.x-1, m_Size.y-1, 0, 0, 0, 0);
			m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());
			m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));

			m_pOwner->GetCellImage().DrawTiledH(m_pRenderAdapter, ivec2(0, 0), m_Size.x);
			m_pRenderAdapter->DrawText(Font, ivec2(TextPos, 1), m_Text);
		}

		void SetSize(const ivec2 &Size)
		{
			CElement::SetSize(Size);
		}

	private:
		CString m_Text;
		CPropertyList* m_pOwner;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCheckBoxVariantItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCheckBoxVariantItem : public CVariantItem
	{
		F_RTC_DECLARE(CCheckBoxVariantItem, CVariantItem);

	public:
		CCheckBoxVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner)
			: CVariantItem(Key, pVariant, pOwner)
		{
		}

		void Initialize()
		{
			bool bChecked = false;

			m_pVariant->GetValue(bChecked);

			m_CheckBox = TSharedPtr<CCheckBox>(new CCheckBox);
			m_CheckBox->OnChangeSignal.Connect(F_MEMBERFUNCTOR1(OnCheckBoxChange, bool));
			m_CheckBox->OnFocusChangedSignal.Connect(F_MEMBERFUNCTOR1(OnChildFocusChanged, CFocusEvent));
			m_CheckBox->SetChecked(bChecked);

			AddElement(m_CheckBox.StaticCast<CElement>());
		}

		void Draw()
		{
			CVariantItem::Draw();

			const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);
			const int SeparatorX = GetSeparatorPosition();

			m_CheckBox->SetPosition(ivec2(SeparatorX+4, 1));
		}

		void OnCheckBoxChange(bool b)
		{
			m_pVariant->SetValue(b);

			AcquireSelection();
			ConfirmSelection();
			OnVariantChanged();
		}

	private:
		TSharedPtr<CCheckBox> m_CheckBox;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTextBoxVariantItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTextBoxVariantItem : public CVariantItem
	{
	public:
		CTextBoxVariantItem(const CString &Key, CVariant *pVariant, CPropertyList *pOwner, bool bReadOnly)
			: CVariantItem(Key, pVariant, pOwner, bReadOnly)
		{
		}

		void Initialize()
		{
			m_TextBox = TSharedPtr<CTextBox>(new CTextBox);
			m_TextBox->SetText(GetValueAsString());
			m_TextBox->SetReadOnly(m_bReadOnly);
			m_TextBox->SetEmbeddedMode(true);
			m_TextBox->OnTypeSignal.Connect(new TMemberFunctor1<CTextBoxVariantItem, CTypeEvent>(this, &CTextBoxVariantItem::OnType));
			m_TextBox->OnFocusChangedSignal.Connect(new TMemberFunctor1<CTextBoxVariantItem, CFocusEvent>(this, &CTextBoxVariantItem::OnChildFocusChanged));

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
				OnVariantChanged();
			}
		}

		void OnLostFocus()
		{
			CVariantItem::OnLostFocus();

			m_pVariant->SetValue(m_pVariant->GetType(), m_TextBox->GetText());
			m_TextBox->SetText(GetValueAsString());
			OnVariantChanged();
		}

	private:
		TSharedPtr<CTextBox> m_TextBox;
	};
} }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CPropertyList::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, m_CellImage.GetHeight()));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->GetScrollBar()->SetScrollChange(m_CellImage.GetHeight());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CPropertyList::SetContainer(const CContainer &Template, const CContainer &Properties)
{
	m_ListView->Clear();
	m_PropertyContainer.Clear();

	CContainer::CConstContainerIterator It = Template.GetContainerIterator();

	CString Key;
	CString Type;
	CString Value;

	while (It.IsValid())
	{
		bool bValid = false;

		bValid |= (*It)->GetValue("Key", Key);
		bValid |= (*It)->GetValue("Type", Type);
		bValid |= (*It)->GetValue("Value", Value);

		if (!bValid)
			continue;

		// Override default value
		Properties.GetValueAsString(Key, Value);

		if (Type == "category")
		{
			CListViewItemSPtr Item(new NPropertyList::CCategoryItem(Key, this));
			m_ListView->AddItem(Item);
		}
		else
		{
			CVariant::EType VariantType = CVariant::GetTypeFromString(Type);

			if (VariantType != CVariant::T_UNASSIGNED)
			{
				F_ASSERT(!m_PropertyContainer.IsVariantKeyUsed(Key));

				// Read properties
				bool bHidden = false;
				bool bReadOnly = false;

				(*It)->GetValue("bHidden", bHidden);
				(*It)->GetValue("bReadOnly", bReadOnly);

				// Create variant
				CVariant *pVariant = new CVariant;
				m_PropertyContainer.SetVariant(Key, pVariant);

				if (!pVariant->SetValue(CVariant::GetTypeFromString(Type), Value))
				{
					F_TRACE("CPropertyList: An error occured when creating variant '%s' with type '%s' and value '%s'\n", It.GetKey().GetPtr(), Type.GetPtr(), Value.GetPtr());
				}

				// Create list item
				if (!bHidden)
				{
					CListViewItemSPtr Item = CreateVariantItem(Key, pVariant, bReadOnly);
					m_ListView->AddItem(Item);
				}
			}
		}

		++It;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CPropertyList::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);

	m_ListView->SetSize(m_Size);

	// Resize variant items
	int ItemHeight = m_CellImage.GetHeight();

	for (int i = m_ListView->GetNumItems(); i--;)
		m_ListView->GetItem(i)->SetSize(ivec2(m_Size.x, ItemHeight));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateVariantItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListViewItemSPtr CPropertyList::CreateVariantItem(const CString &Key, CVariant *pVariant, bool bReadOnly)
{
	CVariant::EType Type = pVariant->GetType();

	switch (Type)
	{
		case CVariant::T_BOOL:
			return CListViewItemSPtr(new NPropertyList::CCheckBoxVariantItem(Key, pVariant, this));
		default:
			return CListViewItemSPtr(new NPropertyList::CTextBoxVariantItem(Key, pVariant, this, bReadOnly));
	}
}
