// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/string.h>
#include <framework/render/canvas.h>
#include "guipropertylist.h"
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guicheckbox.h"
#include "guitextbox.h"
#include "guiskin.h"

using namespace NFramework;

F_CLASS_REGISTER(CGTK_PropertyList);

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_VariantItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_VariantItem : public CGTK_ListViewItem
	{
		F_CLASS_DECLARE(CGTK_VariantItem, CGTK_ListViewItem);

	public:
		CGTK_VariantItem(CGTK_PropertyList *pOwner, const CString &Key, CVariant *pVariant, const CString &TemplateValue, bool bReadOnly = false)
			: m_pOwner(pOwner), m_Key(Key), m_pVariant(pVariant), m_TemplateValue(TemplateValue), m_bReadOnly(bReadOnly)
		{
			UpdateChangedFlag();
		}

		void Draw()
		{
			CFont *pFont = m_pSkin->GetFont(GTK_FNT_DEFAULT);
			const int SeparatorX = GetSeparatorPosition();
			const int Width = m_Size.x;

			if (m_bReadOnly)
				m_pSkin->Draw16x16Icon(m_pCanvas, ivec2(SeparatorX-16, 0), 12);
			else if (m_bChanged)
				m_pSkin->Draw16x16Icon(m_pCanvas, ivec2(SeparatorX-16, 0), 13);

			if (!m_bReadOnly && IsSelected())
			{
//				m_pCanvas->SetAddColor(m_pSkin->GetPaletteColor(COLOR_SELECTED));
				m_pSkin->DrawTiledH(m_pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);
//				m_pCanvas->SetAddColor(ivec4(0, 0, 0, 0));
			}
			else
				m_pSkin->DrawTiledH(m_pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);

			if (m_bChanged)
			{
//				m_pCanvas->SetAddColor(ivec4(230, 255, 212, 255));
//				m_pCanvas->DrawRect(CCanvasRect(SeparatorX, 0, Width, m_pOwner->GetCellPart().GetHeight()), CColor(230, 255, 212), RD_BLENDMODE_MODULATE);
				m_pSkin->DrawTiledH(m_pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);
//				m_pCanvas->SetAddColor(ivec4(0, 0, 0, 0));
			}
			else
				m_pSkin->DrawTiledH(m_pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);

			m_pCanvas->DrawText(pFont, ivec2(2, 1), COLOR_BLACK, m_Key);
		}

		bool OnMouseDblClick(const CMouse &Mouse, int Button)
		{
			if (Button == MOUSEBUTTON_LEFT && m_bChanged)
			{
				ivec2 AbsPosition = Mouse.GetCursorPosition();
				ivec2 RelPosition = GetRelativePosition(AbsPosition);
				int SepPosition = GetSeparatorPosition();

				if (RelPosition.x >= SepPosition - 16 && RelPosition.x < SepPosition)
				{
					m_pVariant->SetValue(m_pVariant->GetType(), m_TemplateValue);
					OnVariantChanged();
				}
			}

			return true;
		}

	protected:
		virtual void OnVariantChanged()
		{
			CGTK_ElementSP Owner = m_pOwner->m_This.Lock();
			const CRegistryStr &Container = m_pOwner->GetContainer();

			CGTK_PropertyListChangeEvent Event(Owner, &Container, "");
			m_pOwner->Signal_OnChange(Event);

			UpdateChangedFlag();
		}

		CString GetValueAsString() const
		{
			CString Value;
			bool bValueOK = m_pVariant->GetValueAsString(Value);
			F_ASSERT(bValueOK);
			return Value;
		}

		void OnChildFocusChanged(CGTK_FocusEvent Event)
		{
			if (Event.InFocus())
				OnGotFocus();
			else
				OnLostFocus();
		}

		int GetSeparatorPosition() const
		{
			return m_Size.x / 2;
		}

		void UpdateChangedFlag()
		{
			CVariant TemplateVariant;
			TemplateVariant.SetValue(m_pVariant->GetType(), m_TemplateValue);
			m_bChanged = *m_pVariant != TemplateVariant;
		}

	protected:
		bool m_bChanged;
		bool m_bReadOnly;
		CString m_Key;
		CString m_TemplateValue;
		CVariant* m_pVariant;
		CGTK_PropertyList* m_pOwner;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_CategoryItem
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_CategoryItem : public CGTK_ListViewItem
	{
		F_CLASS_DECLARE(CGTK_CategoryItem, CGTK_ListViewItem);

	public:
		CGTK_CategoryItem(CGTK_PropertyList *pOwner, const CString &Text) : m_Text(Text), m_pOwner(pOwner)
		{
		}

		void Draw()
		{
			CFont *pFont = m_pSkin->GetFont(GTK_FNT_DEFAULT_BOLD);

			int TextWidth = m_pCanvas->MeasureText(pFont, GTK_FONTSIZE, m_Text);
			int TextPos = m_Size.x/2 - TextWidth/2;

			m_pCanvas->DrawRect(CCanvasRect(0, 0, m_Size.x-1, m_Size.y-1), m_pSkin->GetPaletteColor(GTK_COLOR_SELECTED_OUT_OF_FOCUS));
			m_pSkin->DrawTiledH(m_pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), m_Size.x);
			m_pCanvas->DrawText(pFont, ivec2(TextPos, 1), COLOR_BLACK, m_Text);
		}

		void SetSize(const ivec2 &Size)
		{
			CGTK_Element::SetSize(Size);
		}

	private:
		CString m_Text;
		CGTK_PropertyList* m_pOwner;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_VariantItem_CheckBox
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_VariantItem_CheckBox : public CGTK_VariantItem
	{
		F_CLASS_DECLARE(CGTK_VariantItem_CheckBox, CGTK_VariantItem);

	public:
		CGTK_VariantItem_CheckBox(CGTK_PropertyList *pOwner, const CString &Key, CVariant *pVariant, const CString &TemplateValue)
			: CGTK_VariantItem(pOwner, Key, pVariant, TemplateValue)
		{
		}

		void Initialize()
		{
			bool bChecked = false;

			m_pVariant->GetValue(bChecked);

			m_CheckBox = TSharedPtr<CGTK_CheckBox>(FNew CGTK_CheckBox);
			m_CheckBox->Signal_OnChange.AddListener(F_MEMBERFUNCTOR1(OnCheckBoxChange, bool));
			m_CheckBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, CGTK_FocusEvent));
			m_CheckBox->SetChecked(bChecked);

			AddElement(m_CheckBox);
		}

		void Draw()
		{
			CGTK_VariantItem::Draw();

			CFont *pFont = m_pSkin->GetFont(GTK_FNT_DEFAULT);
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

		void OnVariantChanged()
		{
			CGTK_VariantItem::OnVariantChanged();

			bool bChecked;
			m_pVariant->GetValue(bChecked);
			m_CheckBox->SetChecked(bChecked);
		}

	private:
		TSharedPtr<CGTK_CheckBox> m_CheckBox;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_VariantItem_TextBox
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_VariantItem_TextBox : public CGTK_VariantItem
	{
		F_CLASS_DECLARE(CGTK_VariantItem_TextBox, CGTK_VariantItem);

	public:
		CGTK_VariantItem_TextBox(CGTK_PropertyList *pOwner, const CString &Key, CVariant *pVariant, const CString &TemplateValue, bool bReadOnly)
			: CGTK_VariantItem(pOwner, Key, pVariant, TemplateValue, bReadOnly)
		{
		}

		void Initialize()
		{
			m_TextBox = TSharedPtr<CGTK_TextBox>(FNew CGTK_TextBox);
			m_TextBox->SetText(GetValueAsString());
			m_TextBox->SetReadOnly(m_bReadOnly);
			m_TextBox->SetEmbeddedMode(true);
			m_TextBox->Signal_OnType.AddListener(F_MEMBERFUNCTOR1(OnType, CGTK_TypeEvent));
			m_TextBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, CGTK_FocusEvent));

			AddElement(m_TextBox);
		}

		void Draw()
		{
			const ivec2 Offset(1, 1);
			const int SeparatorX = GetSeparatorPosition();

			m_TextBox->SetPosition(Offset + ivec2(SeparatorX, 0));
			m_TextBox->SetSize(ivec2(m_Size.x - SeparatorX, m_Size.y) - Offset);

			CGTK_VariantItem::Draw();
		}

		void OnType(CGTK_TypeEvent Event)
		{
			AcquireSelection();
			ConfirmSelection();

			if (Event.GetKey() == KEY_ENTER)
			{
				m_pVariant->SetValue(m_pVariant->GetType(), m_TextBox->GetText());
				m_TextBox->SetText(GetValueAsString());
				OnVariantChanged();
			}
		}

		void OnGotFocus()
		{
			AcquireSelection();
			ConfirmSelection();
		}

		void OnLostFocus()
		{
			CGTK_VariantItem::OnLostFocus();

			m_pVariant->SetValue(m_pVariant->GetType(), m_TextBox->GetText());

			OnVariantChanged();
		}

		void OnVariantChanged()
		{
			CGTK_VariantItem::OnVariantChanged();
			m_TextBox->SetText(GetValueAsString());
		}

	protected:
		TSharedPtr<CGTK_TextBox> m_TextBox;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_VariantItem_Slider
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_VariantItem_Slider : public CGTK_VariantItem_TextBox
	{
		F_CLASS_DECLARE(CGTK_VariantItem_Slider, CGTK_VariantItem);

	public:
		CGTK_VariantItem_Slider(CGTK_PropertyList *pOwner, const CString &Key, CVariant *pVariant, const CString &TemplateValue)
			: CGTK_VariantItem_TextBox(pOwner, Key, pVariant, TemplateValue, false), m_bLocked(false)
		{
		}

		bool OnMouseClick(const CMouse &, int Button)
		{
			m_bLocked = true;
			m_pSystem->LockElement(m_This.Lock());
			return true;
		}

		bool OnMouseRelease(const CMouse &, int Button)
		{
			m_bLocked = false;
			m_pSystem->UnlockElement();

			return true;
		}

		bool OnMouseMove(const CMouse &Mouse)
		{
			if (!m_bLocked)
				return true;

			fp32 Delta = (fp32)Mouse.GetMovement().y;
			fp32 Value;
			
			m_pVariant->GetValue(Value);
			m_pVariant->SetValue(Value - 0.01f * FSign(Delta)*Delta*Delta);
			m_TextBox->SetText(GetValueAsString());

			OnVariantChanged();

			return true;
		}

	private:
		bool m_bLocked;
	};
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_PropertyList::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("PropertyFile");

	ivec4 CellRect;
	ivec2 CellBorderSize;

	Container.GetValue("Cell", CellRect);
	Container.GetValue("CellBorderSize", CellBorderSize);

	m_SkinPart_Cell = CGTK_SkinPart(CellRect, CellBorderSize);

	// Create listview
	m_ListView.Reset(FNew CGTK_ListView);
	AddElement(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_PropertyList::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	m_ListView->SetProperties(Reg.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, m_SkinPart_Cell.GetHeight()));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->GetScrollBar()->SetScrollChange(m_SkinPart_Cell.GetHeight());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_PropertyList::SetContainer(const CContainer &Template, const CContainer &Properties)
{
	m_ListView->Clear();
	m_PropertyContainer.Clear();

	CContainer::CConstContainerIterator It = Template.GetContainerIterator();

	CString Key;
	CString Type;
	CString Value;
	CString TemplateValue;

	while (It)
	{
		bool bValid = false;

		bValid |= (*It)->GetValue("Key", Key);
		bValid |= (*It)->GetValue("Type", Type);
		bValid |= (*It)->GetValue("Value", TemplateValue);

		if (!bValid)
			continue;

		// Set value to template value then attempt to override it
		Value = TemplateValue;
		Properties.GetValueAsString(Key, Value);

		if (Type == "category")
		{
			CGTK_ListViewItemSP Item(FNew CGTK_CategoryItem(this, Key));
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
				CVariant *pVariant = FNew CVariant;
				m_PropertyContainer.SetVariant(Key, pVariant);

				if (!pVariant->SetValue(CVariant::GetTypeFromString(Type), Value))
				{
					F_TRACE("CGTK_PropertyList: An error occured when creating variant '%s' with type '%s' and value '%s'\n", It.GetKey().GetPtr(), Type.GetPtr(), Value.GetPtr());
				}

				// Create list item
				if (!bHidden)
				{
					// Try to override the key with a display name
					(*It)->GetValue("Name", Key);

					CGTK_ListViewItemSP Item = CreateVariantItem(Key, pVariant, TemplateValue, bReadOnly);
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
void CGTK_PropertyList::SetSize(const ivec2 &Size)
{
	CGTK_Element::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateVariantItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ListViewItemSP CGTK_PropertyList::CreateVariantItem(const CString &Key, CVariant *pVariant, const CString &TemplateValue, bool bReadOnly)
{
	CVariant::EType Type = pVariant->GetType();

	switch (Type)
	{
		case CVariant::T_BOOL:
			return CGTK_ListViewItemSP(FNew CGTK_VariantItem_CheckBox(this, Key, pVariant, TemplateValue));
		case CVariant::T_FLOAT32:
			return CGTK_ListViewItemSP(FNew CGTK_VariantItem_Slider(this, Key, pVariant, TemplateValue));
		default:
			return CGTK_ListViewItemSP(FNew CGTK_VariantItem_TextBox(this, Key, pVariant, TemplateValue, bReadOnly));
	}
}
