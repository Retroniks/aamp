// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/adt/string.h>
#include <framework/render/canvas.h>
#include "guipropertylist.h"
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guicheckbox.h"
#include "guitextbox.h"
#include "guiskin.h"

F_CLASS_REGISTER(FGTKPropertyList);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKCategoryItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKCategoryItem : public FGTKListViewItem
{
	F_CLASS_DECLARE(FGTKCategoryItem, FGTKListViewItem);

public:
	FGTKCategoryItem(FGTKPropertyList* pOwner, const FString& Text) : m_Text(Text), m_pOwner(pOwner)
	{
	}

	void OnPaint(FCanvas* pCanvas)
	{
		FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

		int TextWidth = pCanvas->MeasureText(pFont, GetDefaultFontSize(), m_Text);
		int TextPos = m_Size.x/2 - TextWidth/2;

		pCanvas->PaintRect(FCanvasRect(0, 0, m_Size.x-1, m_Size.y-1), m_pSkin->GetColor(GTK_COLOR_HIGHLIGHT_INACTIVE));
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), m_Size.x);
		pCanvas->PaintText(pFont, ivec2(TextPos, 1), F_COLOR_BLACK, m_Text, GetDefaultFontSize());
	}

	void SetSize(const ivec2& Size)
	{
		FGTKElement::SetSize(Size);
	}

private:
	FString m_Text;
	FGTKPropertyList* m_pOwner;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_CheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_CheckBox : public FGTKPropertyItem
{
	F_CLASS_DECLARE(FGTKPropertyItem_CheckBox, FGTKPropertyItem);

public:
	FGTKPropertyItem_CheckBox(FGTKPropertyList* pOwner, const FString& Key, FProperty* pProperty, const FString& TemplateValue)
		: FGTKPropertyItem(pOwner, Key, pProperty, TemplateValue)
	{
	}

	void OnCreate(FGTKRoot* pRoot)
	{
		FGTKPropertyItem::OnCreate(pRoot);

		bool bChecked = false;

		m_pProperty->GetValue(bChecked);

		m_CheckBox = FSharedPtr<FGTKCheckBox>(FNew FGTKCheckBox);
		m_CheckBox->Signal_OnChange.AddListener(F_MEMBERFUNCTOR1(OnCheckBoxChange, bool));
		m_CheckBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, FGTKFocusEvent));
		m_CheckBox->SetChecked(bChecked);

		AddChild(m_CheckBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		FGTKPropertyItem::OnPaint(pCanvas);

		FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
		const int SeparatorX = GetSeparatorPosition();

		m_CheckBox->SetPosition(ivec2(SeparatorX+4, 1));
	}

	void OnCheckBoxChange(bool b)
	{
		m_pProperty->SetValue(b);

		AcquireSelection();
		ConfirmSelection();
		OnPropertyChanged(false);
	}

	void OnPropertyChanged(bool bDefaultValue)
	{
		FGTKPropertyItem::OnPropertyChanged(bDefaultValue);

		bool bChecked;
		m_pProperty->GetValue(bChecked);
		m_CheckBox->SetChecked(bChecked);
	}

private:
	FSharedPtr<FGTKCheckBox> m_CheckBox;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_TextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_TextBox : public FGTKPropertyItem
{
	F_CLASS_DECLARE(FGTKPropertyItem_TextBox, FGTKPropertyItem);

public:
	FGTKPropertyItem_TextBox(FGTKPropertyList* pOwner, const FString& Key, FProperty* pProperty, const FString& TemplateValue, bool bReadOnly)
		: FGTKPropertyItem(pOwner, Key, pProperty, TemplateValue, bReadOnly)
	{
	}

	void OnCreate(FGTKRoot* pRoot)
	{
		FGTKPropertyItem::OnCreate(pRoot);

		m_TextBox = FSharedPtr<FGTKTextBox>(FNew FGTKTextBox);
		m_TextBox->SetText(GetValueAsString());
		m_TextBox->SetReadOnly(m_bReadOnly);
		m_TextBox->SetEmbeddedMode(true);
		m_TextBox->Signal_OnType.AddListener(F_MEMBERFUNCTOR1(OnType, FGTKTypeEvent));
		m_TextBox->Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, FGTKFocusEvent));

		AddChild(m_TextBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		const ivec2 Offset(1, 1);
		const int SeparatorX = GetSeparatorPosition();

		m_TextBox->SetPosition(Offset + ivec2(SeparatorX, 0));
		m_TextBox->SetSize(ivec2(m_Size.x - SeparatorX, m_Size.y) - Offset);

		FGTKPropertyItem::OnPaint(pCanvas);
	}

	void OnType(FGTKTypeEvent Event)
	{
		AcquireSelection();
		ConfirmSelection();

		if (Event.GetKey() == FKEY_ENTER)
		{
			m_pProperty->SetValue(m_pProperty->GetType(), m_TextBox->GetText());
			m_TextBox->SetText(GetValueAsString());
			OnPropertyChanged(false);
		}
	}

	void OnGotFocus()
	{
		AcquireSelection();
		ConfirmSelection();
	}

	void OnLostFocus()
	{
		FGTKPropertyItem::OnLostFocus();

		m_pProperty->SetValue(m_pProperty->GetType(), m_TextBox->GetText());

		OnPropertyChanged(false);
	}

	void OnPropertyChanged(bool bDefaultValue)
	{
		FGTKPropertyItem::OnPropertyChanged(bDefaultValue);
		m_TextBox->SetText(GetValueAsString());
	}

protected:
	FSharedPtr<FGTKTextBox> m_TextBox;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_Slider
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_Slider : public FGTKPropertyItem_TextBox
{
	F_CLASS_DECLARE(FGTKPropertyItem_Slider, FGTKPropertyItem);

public:
	FGTKPropertyItem_Slider(FGTKPropertyList* pOwner, const FString& Key, FProperty* pProperty, const FString& TemplateValue)
		: FGTKPropertyItem_TextBox(pOwner, Key, pProperty, TemplateValue, false), m_bLocked(false)
	{
	}

	bool OnMouseClick(const CMouse&, int Button)
	{
		m_bLocked = true;
		m_pRoot->LockChild(m_This.Lock());
		return true;
	}

	bool OnMouseRelease(const CMouse&, int Button)
	{
		m_bLocked = false;
		m_pRoot->UnlockChild();

		return true;
	}

	bool OnMouseMove(const CMouse& Mouse)
	{
		if (!m_bLocked)
			return true;

		fp32 Delta = (fp32)Mouse.GetMovement().y;
		fp32 Value;

		m_pProperty->GetValue(Value);
		m_pProperty->SetValue(Value - 0.01f * FSign(Delta)*Delta*Delta);
		m_TextBox->SetText(GetValueAsString());

		OnPropertyChanged(false);

		return true;
	}

private:
	bool m_bLocked;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	const FRegistry<>& Container = m_pSkin->GetElementProperties("PropertyFile");

	ivec4 CellRect;
	ivec2 CellBorderSize;

	Container.GetValue("Cell", CellRect);
	Container.GetValue("CellBorderSize", CellBorderSize);

	m_SkinPart_Cell = FGTKSkinPart(CellRect, CellBorderSize);

	// Create listview
	m_ListView.Reset(FNew FGTKListView);
	AddChild(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::OnProperties(const FRegistry<>& Reg)
{
	FGTKElement::OnProperties(Reg);

	m_ListView->OnProperties(Reg.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, m_SkinPart_Cell.GetHeight()));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->GetScrollBar()->SetScrollChange(m_SkinPart_Cell.GetHeight());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::SetProperties(const FRegistryStr& Template, const FRegistryStr& Properties)
{
	m_ListView->Clear();
	m_Properties.Clear();

	FRegistryStr::LConstContainerIterator It = Template.GetContainerIterator();

	FString Key;
	FString Value;
	FString TemplateValue;
	FString Type;
	FString EditType;

	while (It)
	{
		bool bValid = false;

		bValid |= (*It)->GetValue("Key", Key);
		bValid |= (*It)->GetValue("Type", Type);
		bValid |= (*It)->GetValue("Value", TemplateValue);

		(*It)->GetValue("EditType", EditType, FString(""));

		if (!bValid)
			continue;

		// Set value to template value then attempt to override it
		Value = TemplateValue;
		Properties.GetValueAsString(Key, Value);

		if (Type == "category")
		{
			FGTKListViewItemSP Item(FNew FGTKCategoryItem(this, Key));
			m_ListView->AddItem(Item);
		}
		else
		{
			FProperty::LType PropertyType = FProperty::GetTypeFromString(Type);

			if (PropertyType != FProperty::T_UNASSIGNED)
			{
				F_ASSERT(!m_Properties.IsPropertyKeyUsed(Key));

				// Read properties
				bool bHidden = false;
				bool bReadOnly = false;

				if (bHidden)
					continue;

				(*It)->GetValue("bHidden", bHidden);
				(*It)->GetValue("bReadOnly", bReadOnly);

				// Create property
				FProperty* pProperty = FNew FProperty;
				m_Properties.SetProperty(Key, pProperty);

				if (!pProperty->SetValue(FProperty::GetTypeFromString(Type), Value))
				{
					FTraceMessage("FGTKPropertyList: An error occured when creating property '%s' with type '%s' and value '%s'\n", It.GetKey().GetPtr(), Type.GetPtr(), Value.GetPtr());
				}

				// Create list item
				if (!bHidden)
				{
					// Attempt to override the key with a display name
					(*It)->GetValue("Name", Key);

					FGTKListViewItemSP Item = CreatePropertyItem(pProperty, Key, EditType, TemplateValue, bReadOnly);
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
void FGTKPropertyList::SetSize(const ivec2& Size)
{
	FGTKElement::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreatePropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKListViewItemSP FGTKPropertyList::CreatePropertyItem(FProperty* pProperty, const FString& Key, const FString& EditType, const FString& TemplateValue, bool bReadOnly)
{
	FProperty::LType Type = pProperty->GetType();

	switch (Type)
	{
		case FProperty::T_BOOL:
			return FGTKListViewItemSP(FNew FGTKPropertyItem_CheckBox(this, Key, pProperty, TemplateValue));
		case FProperty::T_FLOAT32:
			return FGTKListViewItemSP(FNew FGTKPropertyItem_Slider(this, Key, pProperty, TemplateValue));
		default:
			return FGTKListViewItemSP(FNew FGTKPropertyItem_TextBox(this, Key, pProperty, TemplateValue, bReadOnly));
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKPropertyItem::FGTKPropertyItem(FGTKPropertyList* pOwner, const FString& Key, FProperty* pProperty, const FString& TemplateValue, bool bReadOnly)
: m_pOwner(pOwner), m_Key(Key), m_pProperty(pProperty), m_TemplateValue(TemplateValue), m_bReadOnly(bReadOnly)
{
	UpdateChangedFlag();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
	const int SeparatorX = GetSeparatorPosition();
	const int Width = m_Size.x;

	if (m_bReadOnly)
		m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 12);
	else if (m_bChanged)
		m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 13);

	if (!m_bReadOnly && IsSelected())
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);
	else
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(0, 0), SeparatorX);

	if (m_bChanged)
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);
	else
		m_pSkin->PaintTileH(pCanvas, m_pOwner->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);

	pCanvas->PaintText(pFont, ivec2(2, 1), F_COLOR_BLACK, m_Key, GetDefaultFontSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDblClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKPropertyItem::OnMouseDblClick(const CMouse& Mouse, int Button)
{
	if (Button == FMOUSEBUTTON_LEFT && m_bChanged)
	{
		ivec2 AbsPosition = Mouse.GetCursorPosition();
		ivec2 RelPosition = GetRelativePosition(AbsPosition);
		int SepPosition = GetSeparatorPosition();

		if (RelPosition.x >= SepPosition - 16 && RelPosition.x < SepPosition)
		{
			m_pProperty->SetValue(m_pProperty->GetType(), m_TemplateValue);
			OnPropertyChanged(true);
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPropertyChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::OnPropertyChanged(bool bDefaultValue)
{
	if (m_)

	FGTKElementSP Owner = m_pOwner->m_This.Lock();

	if (bDefaultValue)
		m_pOwner->Signal_OnChange(FGTKPropertyListChangeEvent(Owner, 0x0, m_Key));
	else
		m_pOwner->Signal_OnChange(FGTKPropertyListChangeEvent(Owner, m_pProperty, m_Key));

	UpdateChangedFlag();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FGTKPropertyItem::GetValueAsString() const
{
	FString Value;
	bool bValueOK = m_pProperty->GetValueAsString(Value);
	F_ASSERT(bValueOK);
	return Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChildFocusChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::OnChildFocusChanged(FGTKFocusEvent Event)
{
	if (Event.InFocus())
		OnGotFocus();
	else
		OnLostFocus();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateChangedFlag
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::UpdateChangedFlag()
{
	FProperty TemplateProperty;
	TemplateProperty.SetValue(m_pProperty->GetType(), m_TemplateValue);
	m_bChanged = *m_pProperty != TemplateProperty;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::IsChanged() const
{
	return m_
}
