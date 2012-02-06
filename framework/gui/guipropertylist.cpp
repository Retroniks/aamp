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

#define F_TEMPLATEKEY_KEY			"Key"
#define F_TEMPLATEKEY_VALUE			"Value"
#define F_TEMPLATEKEY_CONSTRAINT	"Constraint"
#define F_TEMPLATEKEY_HIDDEN		"bHidden"
#define F_TEMPLATEKEY_READONLY		"bReadOnly"

F_CLASS_REGISTER(FGTKPropertyList);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyConstraint_Clamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyConstraint_Clamp : public FGTKPropertyConstraint
{
	F_CLASS_DECLARE(FGTKPropertyConstraint_Clamp, FGTKPropertyConstraint);

public:
	virtual bool OnCreate(const FPropertyTreeStringKey& Template, FProperty::LType PropertyType)
	{
		if (!Template.IsPropertyKeyUsed("ConstraintMin"))
		{
			FTraceMessage("FGTKPropertyConstraint_Clamp: 'ConstraintMin' key is missing from clamp property constraint\n");
			return false;
		}
		if (!Template.IsPropertyKeyUsed("ConstraintMax"))
		{
			FTraceMessage("FGTKPropertyConstraint_Clamp: 'ConstraintMax' key is missing from clamp property constraint\n");
			return false;
		}

		m_Min = Template.GetProperty("ConstraintMin");
		m_Max = Template.GetProperty("ConstraintMax");

		if (PropertyType != m_Min.GetType() || PropertyType != m_Max.GetType())
		{
			FTraceMessage("FGTKPropertyConstraint_Clamp: 'ConstraintMin' and 'ConstraintMax' must match the value type\n");
			return false;
		}

		return true;
	}

	virtual void OnConstrain(FProperty& rProperty)
	{
		if (rProperty.GetType() == FProperty::T_FLOAT32)
		{
			rProperty.m_Value_Int = FClamp(rProperty.m_Value_Int, m_Min.m_Value_Int, m_Max.m_Value_Int);
		}
		else if (rProperty.GetType() == FProperty::T_INT32)
		{
			rProperty.m_Value_Float = FClamp(rProperty.m_Value_Float, m_Min.m_Value_Float, m_Max.m_Value_Float);
		}
		else if (rProperty.GetType() == FProperty::T_VEC2)
		{
			rProperty.m_Value_Vec2[0] = FClamp(rProperty.m_Value_Vec2[0], m_Min.m_Value_Vec2[0], m_Max.m_Value_Vec2[0]);
			rProperty.m_Value_Vec2[1] = FClamp(rProperty.m_Value_Vec2[1], m_Min.m_Value_Vec2[1], m_Max.m_Value_Vec2[1]);
		}
		else if (rProperty.GetType() == FProperty::T_VEC3)
		{
			rProperty.m_Value_Vec3[0] = FClamp(rProperty.m_Value_Vec3[0], m_Min.m_Value_Vec3[0], m_Max.m_Value_Vec3[0]);
			rProperty.m_Value_Vec3[1] = FClamp(rProperty.m_Value_Vec3[1], m_Min.m_Value_Vec3[1], m_Max.m_Value_Vec3[1]);
			rProperty.m_Value_Vec3[2] = FClamp(rProperty.m_Value_Vec3[2], m_Min.m_Value_Vec3[2], m_Max.m_Value_Vec3[2]);
		}
		else if (rProperty.GetType() == FProperty::T_VEC4)
		{
			rProperty.m_Value_Vec4[0] = FClamp(rProperty.m_Value_Vec4[0], m_Min.m_Value_Vec4[0], m_Max.m_Value_Vec4[0]);
			rProperty.m_Value_Vec4[1] = FClamp(rProperty.m_Value_Vec4[1], m_Min.m_Value_Vec4[1], m_Max.m_Value_Vec4[1]);
			rProperty.m_Value_Vec4[2] = FClamp(rProperty.m_Value_Vec4[2], m_Min.m_Value_Vec4[2], m_Max.m_Value_Vec4[2]);
			rProperty.m_Value_Vec4[3] = FClamp(rProperty.m_Value_Vec4[3], m_Min.m_Value_Vec4[3], m_Max.m_Value_Vec4[3]);
		}
	}

private:
	FProperty m_Min;
	FProperty m_Max;
};
F_CLASS_REGISTER(FGTKPropertyConstraint_Clamp);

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
	void OnCreate(FGTKRoot* pRoot)
	{
		FGTKPropertyItem::OnCreate(pRoot);

		bool bChecked = false;

		GetPropertyValue(bChecked);

		m_CheckBox = FSharedPtr<FGTKCheckBox>(FNew FGTKCheckBox);
		m_CheckBox->m_Signal_OnChange.AddListener(F_MEMBERFUNCTOR1(OnCheckBoxChange, bool));
		m_CheckBox->m_Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, FGTKFocusEvent));
		m_CheckBox->SetChecked(bChecked);

		AddChild(m_CheckBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		FGTKPropertyItem::OnPaint(pCanvas);

		FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
		const int SeparatorX = GetSeparatorX();

		m_CheckBox->SetPosition(ivec2(SeparatorX+4, 1));
	}

	void OnCheckBoxChange(bool b)
	{
		SetPropertyValue(b);

		AcquireSelection();
		ConfirmSelection();
	}

	void OnPropertyChanged()
	{
		bool bChecked;
		GetPropertyValue(bChecked);
		m_CheckBox->SetChecked(bChecked);
	}

private:
	FSharedPtr<FGTKCheckBox> m_CheckBox;
};
F_CLASS_REGISTER(FGTKPropertyItem_CheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_TextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_TextBox : public FGTKPropertyItem
{
	F_CLASS_DECLARE(FGTKPropertyItem_TextBox, FGTKPropertyItem);

public:
	FGTKPropertyItem_TextBox()
	{
		m_bAnythingTyped = false;
	}

	void OnCreate(FGTKRoot* pRoot)
	{
		FGTKPropertyItem::OnCreate(pRoot);

		m_TextBox = FSharedPtr<FGTKTextBox>(FNew FGTKTextBox);
		m_TextBox->SetText(GetPropertyValueAsString());
		m_TextBox->SetReadOnly(IsReadOnly());
		m_TextBox->SetEmbeddedMode(true);
		m_TextBox->m_Signal_OnKeyboardEvent.AddListener(F_MEMBERFUNCTOR1(OnType, FGTKInputEvent));
		m_TextBox->m_Signal_OnFocusChanged.AddListener(F_MEMBERFUNCTOR1(OnChildFocusChanged, FGTKFocusEvent));

		AddChild(m_TextBox);
	}

	void OnPaint(FCanvas* pCanvas)
	{
		const ivec2 Offset(1, 1);
		const int SeparatorX = GetSeparatorX();

		m_TextBox->SetPosition(Offset + ivec2(SeparatorX, 0));
		m_TextBox->SetSize(ivec2(m_Size.x - SeparatorX, m_Size.y) - Offset);

		FGTKPropertyItem::OnPaint(pCanvas);
	}

	void OnType(FGTKInputEvent Event)
	{
		const FInputEvent& InputEvent = Event.GetInputEvent();

		AcquireSelection();
		ConfirmSelection();

		if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_ENTER)
		{
			if (m_bAnythingTyped)
				UpdateProperty();
		}
		else
			m_bAnythingTyped = true;
	}

	void OnFocusGained()
	{
		AcquireSelection();
		ConfirmSelection();

		m_bAnythingTyped = false;
	}

	void OnFocusLost()
	{
		FGTKPropertyItem::OnFocusLost();

		if (m_bAnythingTyped)
			UpdateProperty();
	}

	void UpdateProperty()
	{
		SetPropertyValueFromString(m_TextBox->GetText());
		m_TextBox->SetText(GetPropertyValueAsString());
	}

	void OnPropertyChanged()
	{
		m_TextBox->SetText(GetPropertyValueAsString());
	}

protected:
	FSharedPtr<FGTKTextBox> m_TextBox;
	bool m_bAnythingTyped;
};
F_CLASS_REGISTER(FGTKPropertyItem_TextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_Slider
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_Slider : public FGTKPropertyItem_TextBox
{
	F_CLASS_DECLARE(FGTKPropertyItem_Slider, FGTKPropertyItem);

public:
	FGTKPropertyItem_Slider() : m_bLocked(false)
	{
	}

	bool OnMouseClick(const FInputState&, int Button)
	{
		m_bLocked = true;
		m_pRoot->LockChild(m_This.Lock());
		return true;
	}

	bool OnMouseRelease(const FInputState&, int Button)
	{
		m_bLocked = false;
		m_pRoot->UnlockChild();

		return true;
	}

	bool OnMouseMove(const FInputState& InputState)
	{
		if (!m_bLocked)
			return true;

		const ivec2& MouseMovement = InputState.GetMouseMovement();

		fp32 Delta;
		fp32 Value = 0.0f;

		if (FAbs(MouseMovement[0]) > FAbs(MouseMovement[1]))
			Delta = (fp32)MouseMovement[0];
		else
			Delta = (fp32)MouseMovement[1];

		GetPropertyValue(Value);
		SetPropertyValue(Value + 0.01f * FSign(Delta)*Delta*Delta);

		return true;
	}

private:
	bool m_bLocked;
};
F_CLASS_REGISTER(FGTKPropertyItem_Slider);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem_SliderLimited
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem_SliderLimited : public FGTKPropertyItem_TextBox
{
	F_CLASS_DECLARE(FGTKPropertyItem_SliderLimited, FGTKPropertyItem);

public:
	bool OnMouseMove(const FInputState& InputState)
	{
		if (InputState.IsDown(F_INPUT_MOUSE_0))
		{
			int x = GetRelativePosition(InputState.GetMousePosition()).x;
			int SeparatorX = GetSeparatorX();

			fp32 Delta = (fp32)InputState.GetMouseMovement().y;
			fp32 Value = 100.0f * (x - SeparatorX) / (m_Size.x - SeparatorX);

			SetPropertyValue(Value);
		}

		return true;
	}

	void OnPaint(FCanvas* pCanvas)
	{
		fp32 Value = 0.0f;
		GetPropertyValue(Value);

		Value = FSaturate(Value / 100.0f);

		int x0 = GetSeparatorX();
		int x1 = x0 + int(Value * (m_Size.x - x0));

		FCanvasRect Rect(x0, 0, x1, m_Size.y-1);

		pCanvas->PaintRect(Rect, FColor32(0, 0, 0, 16));

		FGTKPropertyItem_TextBox::OnPaint(pCanvas);
	}
};
F_CLASS_REGISTER(FGTKPropertyItem_SliderLimited);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	const FPropertyTree<>& Properties = m_pSkin->GetElementProperties("PropertyFile");

	ivec4 CellRect;
	ivec2 CellBorderSize;

	Properties.GetValue("Cell", CellRect);
	Properties.GetValue("CellBorderSize", CellBorderSize);

	m_SkinPart_Cell = FGTKSkinPart(CellRect, CellBorderSize);

	// Create listview
	m_ListView.Reset(FNew FGTKListView);
	AddChild(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	m_ListView->OnProperties(Properties.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, m_SkinPart_Cell.GetHeight()));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->GetScrollBar()->SetScrollChange(m_SkinPart_Cell.GetHeight());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::SetProperties(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& Properties)
{
	m_ListView->Clear();
	m_Properties = Properties;
	m_TemplateProperties.Clear();

	FPropertyTreeStringKey::LConstContainerIterator It = Template.GetContainerIterator();

	while (It)
	{
		FGTKListViewItemSP Item = CreatePropertyItem(**It);
		if (Item)
			m_ListView->AddItem(Item);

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
FGTKListViewItemSP FGTKPropertyList::CreatePropertyItem(const FPropertyTreeStringKey& Template)
{
	FString Key;

	bool bValid = Template.GetValue(F_TEMPLATEKEY_KEY, Key);

	FGTKListViewItemSP ListItem;

	if (!bValid)
		return ListItem;

 	if (!Template.IsPropertyKeyUsed(F_TEMPLATEKEY_VALUE))
	{
		ListItem.Reset(FNew FGTKCategoryItem(this, Key));
	}
	else
	{
		F_ASSERT(!m_TemplateProperties.IsPropertyKeyUsed(Key));

		const FProperty& ValueProperty = Template.GetProperty(F_TEMPLATEKEY_VALUE);

		bool bHidden = Template.GetValue(F_TEMPLATEKEY_HIDDEN, false);
		bool bReadOnly = Template.GetValue(F_TEMPLATEKEY_READONLY, false);

		m_TemplateProperties.SetProperty(Key, ValueProperty);

		if (!bHidden)
		{
			FSharedPtr<FGTKPropertyItem> PropertyItem;

			switch (ValueProperty.GetType())
			{
			case FProperty::T_BOOL:
				PropertyItem.Reset(FNew FGTKPropertyItem_CheckBox);
				break;
			case FProperty::T_FLOAT32:
				PropertyItem.Reset(FNew FGTKPropertyItem_Slider);
				break;
			default:
				PropertyItem.Reset(FNew FGTKPropertyItem_TextBox);
				break;
			}

			// Constraint
			if (Template.IsPropertyKeyUsed(F_TEMPLATEKEY_CONSTRAINT))
			{
				FString ClassName = "FGTKPropertyConstraint_" + Template.GetValue<FString>(F_TEMPLATEKEY_CONSTRAINT);
				FSharedPtr<FGTKPropertyConstraint> Constraint = FClassFactory::Create(ClassName);

				if (Constraint && Constraint->OnCreate(Template, ValueProperty.GetType()))
					PropertyItem->SetConstraint(Constraint);										
			}

			PropertyItem->CreateProperty(this, Key, ValueProperty.GetType(), Template, bReadOnly);
			ListItem = PropertyItem;
		}
	}

	return ListItem;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::SetProperty(const FString& Key, const FProperty& Property)
{
	F_ASSERT2(Property.GetType() == GetProperty(Key).GetType(), "Type mismatch");

	m_Properties.SetProperty(Key, Property);

	m_Signal_OnChange(FGTKPropertyListChangeEvent(m_This.Lock(), m_Properties));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyList::ResetProperty(const FString& Key)
{
	m_Properties.RemoveProperty(Key);

	m_Signal_OnChange(FGTKPropertyListChangeEvent(m_This.Lock(), m_Properties));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FProperty& FGTKPropertyList::GetProperty(const FString& Key)
{
	if (m_Properties.IsPropertyKeyUsed(Key))
		return m_Properties.GetProperty(Key);

	F_ASSERT(m_TemplateProperties.IsPropertyKeyUsed(Key));
	return m_TemplateProperties.GetProperty(Key);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::CreateProperty(FGTKPropertyList* pOwner, const FString& Key, FProperty::LType Type, const FPropertyTreeStringKey& Template, bool bReadOnly)
{
	m_Key = Key;
	m_Type = Type;
	m_pList = pOwner;
	m_bReadOnly = bReadOnly;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);
	const int SeparatorX = GetSeparatorX();
	const int Width = m_Size.x;

	bool bChanged = IsPropertyChanged();

	if (m_bReadOnly)
		m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 12);
	else if (bChanged)
		m_pSkin->PaintIcon16(pCanvas, ivec2(SeparatorX-16, 0), 13);

	if (!m_bReadOnly && IsSelected())
		m_pSkin->PaintTileH(pCanvas, m_pList->GetCellPart(), ivec2(0, 0), SeparatorX);
	else
		m_pSkin->PaintTileH(pCanvas, m_pList->GetCellPart(), ivec2(0, 0), SeparatorX);

	if (bChanged)
		m_pSkin->PaintTileH(pCanvas, m_pList->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);
	else
		m_pSkin->PaintTileH(pCanvas, m_pList->GetCellPart(), ivec2(SeparatorX, 0), Width-SeparatorX);

	pCanvas->PaintText(pFont, ivec2(2, 1), F_COLOR_BLACK, m_Key, GetDefaultFontSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDblClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKPropertyItem::OnMouseDblClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && IsPropertyChanged())
	{
		ivec2 AbsPosition = InputState.GetMousePosition();
		ivec2 RelPosition = GetRelativePosition(AbsPosition);
		int SepPosition = GetSeparatorX();

		if (RelPosition.x >= SepPosition - 16 && RelPosition.x < SepPosition)
		{
			ResetProperty();
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPropertyValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FGTKPropertyItem::GetPropertyValueAsString() const
{
	FString Value;
	bool bValueOK = m_pList->GetProperty(m_Key).GetValueAsString(Value);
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
		OnFocusGained();
	else
		OnFocusLost();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPropertyChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKPropertyItem::IsPropertyChanged() const
{
	return m_pList->GetProperties().IsPropertyKeyUsed(m_Key);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::ResetProperty()
{
	m_pList->ResetProperty(m_Key);

	OnPropertyChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPropertyValueFromString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKPropertyItem::SetPropertyValueFromString(const FString& Value)
{
	FProperty Property;
	Property.SetValue(m_Type, Value);

	if (m_Constraint)
		m_Constraint->OnConstrain(Property);

	m_pList->SetProperty(m_Key, Property);
}
