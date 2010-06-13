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

F_CLASS_REGISTER(CGTK_PropertyList);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_PropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_PropertyItem : public CGTK_ListViewItem
{
	F_CLASS_DECLARE(CGTK_PropertyItem, CGTK_ListViewItem);

public:
	CGTK_PropertyItem(CGTK_PropertyList *pOwner, const FString &Key, FProperty *pProperty, const FString &TemplateValue, bool bReadOnly = false)
		: m_pOwner(pOwner), m_Key(Key), m_pProperty(pProperty), m_TemplateValue(TemplateValue), m_bReadOnly(bReadOnly)
	{
		UpdateChangedFlag();
	}

	void OnPaint(FCanvas* pCanvas)
	{
		FFont *pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
		const int SeparatorX = GetSeparatorPosition();
		const int Width = m_Size.x;

		if (m_bReadOnly)
			m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 12);
		else if (m_bChanged)
			m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 13);

		if (!m_bReadOnly && IsSelected())
		{
//				pCanvas->SetAddColor(m_pSkin->GetColor(COLOR_SELECTED));
			m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);
//				pCanvas->SetAddColor(ivec4(0, 0, 0, 0));
		}
		else
			m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);

		if (m_bChanged)
		{
//				pCanvas->SetAddColor(ivec4(230, 255, 212, 255));
//				pCanvas->PaintRect(FCanvasRect(SeparatorX, 0, Width, m_pOwner->GetCellPart().GetHeight()), FColor(230, 255, 212), RD_BLENDMODE_MODULATE);
			m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);
//				pCanvas->SetAddColor(ivec4(0, 0, 0, 0));
		}
		else
			m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);

		pCanvas->PaintText(pFont, ivec2(2, 1), F_COLOR_BLACK, m_Key, GetDefaultFontSize());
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
				m_pProperty->SetValue(m_pProperty->GetType(), m_TemplateValue);
				OnPropertyChanged();
			}
		}

		return true;
	}

protected:
	virtual void OnPropertyChanged()
	{
		CGTK_ElementSP Owner = m_pOwner->m_This.Lock();
		const FRegistryStr &Container = m_pOwner->GetContainer();

		CGTK_PropertyListChangeEvent Event(Owner, &Container, "");
		m_pOwner->Signal_OnChange(Event);

		UpdateChangedFlag();
	}

	FString GetValueAsString() const
	{
		FString Value;
		bool bValueOK = m_pProperty->GetValueAsString(Value);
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
		FProperty TemplateProperty;
		TemplateProperty.SetValue(m_pProperty->GetType(), m_TemplateValue);
		m_bChanged = *m_pProperty != TemplateProperty;
	}

protected:
	bool m_bChanged;
	bool m_bReadOnly;
	FString m_Key;
	FString m_TemplateValue;
	FProperty* m_pProperty;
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
	CGTK_CategoryItem(CGTK_PropertyList *pOwner, const FString &Text) : m_Text(Text), m_pOwner(pOwner)
	{
	}

	void OnPaint(FCanvas* pCanvas)
	{
		FFont *pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT_BOLD);

		int TextWidth = pCanvas->MeasureText(pFont, GetDefaultFontSize(), m_Text);
		int TextPos = m_Size.x/2 - TextWidth/2;

		pCanvas->PaintRect(FCanvasRect(0, 0, m_Size.x-1, m_Size.y-1), m_pSkin->GetColor(GTK_COLOR_HIGHLIGHT_INACTIVE));
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), m_Size.x);
		pCanvas->PaintText(pFont, ivec2(TextPos, 1), F_COLOR_BLACK, m_Text, GetDefaultFontSize());
	}

	void SetSize(const ivec2 &Size)
	{
		CGTK_Element::SetSize(Size);
	}

private:
	FString m_Text;
	CGTK_PropertyList* m_pOwner;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_PropertyItem_CheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_PropertyItem_CheckBox : public CGTK_PropertyItem
{
	F_CLASS_DECLARE(CGTK_PropertyItem_CheckBox, CGTK_PropertyItem);

public:
	CGTK_PropertyItem_CheckBox(CGTK_PropertyList *pOwner, const FString &Key, FProperty *pProperty, const FString &TemplateValue)
		: CGTK_PropertyItem(pOwner, Key, pProperty, TemplateValue)
	{
	}

	void Initialize()
	{
		bool bChecked = false;

		m_pProperty->GetValue(bChecked);

		m_CheckBox = FSharedPtr<CGTK_CheckBox>(FNew CGTK_CheckBox);
		m_CheckBox->Signal_OnChange.AddListener(F_MEMBERFUNCTOR1(OnCheckBoxChange, bool));
		m_CheckBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, CGTK_FocusEvent));
		m_CheckBox->SetChecked(bChecked);

		AddElement(m_CheckBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		CGTK_PropertyItem::OnPaint(pCanvas);

		FFont *pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
		const int SeparatorX = GetSeparatorPosition();

		m_CheckBox->SetPosition(ivec2(SeparatorX+4, 1));
	}

	void OnCheckBoxChange(bool b)
	{
		m_pProperty->SetValue(b);

		AcquireSelection();
		ConfirmSelection();
		OnPropertyChanged();
	}

	void OnPropertyChanged()
	{
		CGTK_PropertyItem::OnPropertyChanged();

		bool bChecked;
		m_pProperty->GetValue(bChecked);
		m_CheckBox->SetChecked(bChecked);
	}

private:
	FSharedPtr<CGTK_CheckBox> m_CheckBox;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_PropertyItem_TextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_PropertyItem_TextBox : public CGTK_PropertyItem
{
	F_CLASS_DECLARE(CGTK_PropertyItem_TextBox, CGTK_PropertyItem);

public:
	CGTK_PropertyItem_TextBox(CGTK_PropertyList *pOwner, const FString &Key, FProperty *pProperty, const FString &TemplateValue, bool bReadOnly)
		: CGTK_PropertyItem(pOwner, Key, pProperty, TemplateValue, bReadOnly)
	{
	}

	void Initialize()
	{
		m_TextBox = FSharedPtr<CGTK_TextBox>(FNew CGTK_TextBox);
		m_TextBox->SetText(GetValueAsString());
		m_TextBox->SetReadOnly(m_bReadOnly);
		m_TextBox->SetEmbeddedMode(true);
		m_TextBox->Signal_OnType.AddListener(F_MEMBERFUNCTOR1(OnType, CGTK_TypeEvent));
		m_TextBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, CGTK_FocusEvent));

		AddElement(m_TextBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		const ivec2 Offset(1, 1);
		const int SeparatorX = GetSeparatorPosition();

		m_TextBox->SetPosition(Offset + ivec2(SeparatorX, 0));
		m_TextBox->SetSize(ivec2(m_Size.x - SeparatorX, m_Size.y) - Offset);

		CGTK_PropertyItem::OnPaint(pCanvas);
	}

	void OnType(CGTK_TypeEvent Event)
	{
		AcquireSelection();
		ConfirmSelection();

		if (Event.GetKey() == KEY_ENTER)
		{
			m_pProperty->SetValue(m_pProperty->GetType(), m_TextBox->GetText());
			m_TextBox->SetText(GetValueAsString());
			OnPropertyChanged();
		}
	}

	void OnGotFocus()
	{
		AcquireSelection();
		ConfirmSelection();
	}

	void OnLostFocus()
	{
		CGTK_PropertyItem::OnLostFocus();

		m_pProperty->SetValue(m_pProperty->GetType(), m_TextBox->GetText());

		OnPropertyChanged();
	}

	void OnPropertyChanged()
	{
		CGTK_PropertyItem::OnPropertyChanged();
		m_TextBox->SetText(GetValueAsString());
	}

protected:
	FSharedPtr<CGTK_TextBox> m_TextBox;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_PropertyItem_Slider
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_PropertyItem_Slider : public CGTK_PropertyItem_TextBox
{
	F_CLASS_DECLARE(CGTK_PropertyItem_Slider, CGTK_PropertyItem);

public:
	CGTK_PropertyItem_Slider(CGTK_PropertyList *pOwner, const FString &Key, FProperty *pProperty, const FString &TemplateValue)
		: CGTK_PropertyItem_TextBox(pOwner, Key, pProperty, TemplateValue, false), m_bLocked(false)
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
		
		m_pProperty->GetValue(Value);
		m_pProperty->SetValue(Value - 0.01f * FSign(Delta)*Delta*Delta);
		m_TextBox->SetText(GetValueAsString());

		OnPropertyChanged();

		return true;
	}

private:
	bool m_bLocked;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_PropertyList::Initialize()
{
	const FRegistry<> &Container = m_pSkin->GetElementContainer("PropertyFile");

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
void CGTK_PropertyList::SetProperties(const FRegistry<> &Reg)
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

	CContainer::FConstContainerIterator It = Template.GetContainerIterator();

	FString Key;
	FString Type;
	FString Value;
	FString TemplateValue;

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
			FProperty::LType PropertyType = FProperty::GetTypeFromString(Type);

			if (PropertyType != FProperty::T_UNASSIGNED)
			{
				F_ASSERT(!m_PropertyContainer.IsPropertyKeyUsed(Key));

				// Read properties
				bool bHidden = false;
				bool bReadOnly = false;

				(*It)->GetValue("bHidden", bHidden);
				(*It)->GetValue("bReadOnly", bReadOnly);

				// Create property
				FProperty *pProperty = FNew FProperty;
				m_PropertyContainer.SetProperty(Key, pProperty);

				if (!pProperty->SetValue(FProperty::GetTypeFromString(Type), Value))
				{
					FTraceMsg("CGTK_PropertyList: An error occured when creating property '%s' with type '%s' and value '%s'\n", It.GetKey().GetPtr(), Type.GetPtr(), Value.GetPtr());
				}

				// Create list item
				if (!bHidden)
				{
					// Try to override the key with a display name
					(*It)->GetValue("Name", Key);

					CGTK_ListViewItemSP Item = CreatePropertyItem(Key, pProperty, TemplateValue, bReadOnly);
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
// Function:	CreatePropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ListViewItemSP CGTK_PropertyList::CreatePropertyItem(const FString &Key, FProperty *pProperty, const FString &TemplateValue, bool bReadOnly)
{
	FProperty::LType Type = pProperty->GetType();

	switch (Type)
	{
		case FProperty::T_BOOL:
			return CGTK_ListViewItemSP(FNew CGTK_PropertyItem_CheckBox(this, Key, pProperty, TemplateValue));
		case FProperty::T_FLOAT32:
			return CGTK_ListViewItemSP(FNew CGTK_PropertyItem_Slider(this, Key, pProperty, TemplateValue));
		default:
			return CGTK_ListViewItemSP(FNew CGTK_PropertyItem_TextBox(this, Key, pProperty, TemplateValue, bReadOnly));
	}
}
