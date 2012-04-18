// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_propertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "gui_listview.h"
#include "gui_root.h"

class FCanvas;
class FProperty;
class FGUISkin;
class FGUIListView;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIPropertyListChangeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIPropertyListChangeEvent : public FGUIEvent
{
public:
	FGUIPropertyListChangeEvent(FGUIElementSP Source, const FPropertyTreeStringKey& Properties)
		: FGUIEvent(Source), m_pProperties(&Properties) { }

	const FPropertyTreeStringKey& GetProperties() const { return *m_pProperties; }

private:
	const FPropertyTreeStringKey* m_pProperties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIPropertyList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIPropertyList : public FGUIElement
{
	F_CLASS_DECLARE(FGUIPropertyList, FGUIElement);

	typedef FSharedPtr<FGUIListView> LGUIListViewSP;
	typedef FSignal1<FGUIPropertyListChangeEvent> LSignalChange;

public:
	void OnCreate(FGUIRoot* pRoot);
	void OnProperties(const FPropertyTreeHashKey& );

	void SetSize(const ivec2& Size);
	void SetProperties(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& Properties);

	void SetProperty(const FString& Key, const FProperty& Property);
	void ResetProperty(const FString& Key);
	const FProperty& GetProperty(const FString& Key);

	FGUISkinPart& GetCellPart() { return m_SkinPart_Cell; }
	LGUIListViewSP& GetListView() { return m_ListView; }
	const FPropertyTreeStringKey& GetProperties() const { return m_Properties; }

	LSignalChange m_Signal_OnChange;

protected:
	virtual FGUIListViewItemSP CreatePropertyItem(const FPropertyTreeStringKey&);

private:
	LGUIListViewSP m_ListView;
	FGUISkinPart m_SkinPart_Cell;
	FPropertyTreeStringKey m_Properties;
	FPropertyTreeStringKey m_TemplateProperties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIPropertyConstraint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIPropertyConstraint : public FClass
{
	F_CLASS_DECLARE(FGUIPropertyConstraint, FClass);

public:
	virtual bool OnCreate(const FPropertyTreeStringKey& Template, FProperty::LType PropertyType) pure;
	virtual void OnConstrain(FProperty& rProperty) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIPropertyItem : public FGUIListViewItem
{
	F_CLASS_DECLARE(FGUIPropertyItem, FGUIListViewItem);

public:
	virtual void CreateProperty(FGUIPropertyList* pOwner, const FString& Key, FProperty::LType Type, const FPropertyTreeStringKey& Template, bool bReadOnly);

	virtual void OnPaint(FCanvas* pCanvas);
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button);

	void SetConstraint(const FSharedPtr<FGUIPropertyConstraint>& Constraint) { m_Constraint = Constraint; }

protected:
	virtual void OnPropertyChanged() { }
	virtual void OnChildFocusChanged(FGUIFocusEvent Event);

	void ResetProperty();
	bool IsPropertyChanged() const;
	void SetPropertyValueFromString(const FString& Value);
	FString GetPropertyValueAsString() const;

	template <typename T> void GetPropertyValue(T& rValue);
	template <typename T> void SetPropertyValue(const T& Value);

	bool IsReadOnly() const { return m_bReadOnly; }
	int GetSeparatorX() const { return GetSize().x / 2; }

private:
	FString m_Key;
	FProperty::LType m_Type;
	
	FGUIPropertyList* m_pList;
	
	FSharedPtr<FGUIPropertyConstraint> m_Constraint;

	bool m_bReadOnly;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPropertyValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGUIPropertyItem::GetPropertyValue(T& rValue)
{
	m_pList->GetProperty(m_Key).GetValue(rValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPropertyValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGUIPropertyItem::SetPropertyValue(const T& Value)
{
	FProperty Property;
	Property.SetValue(Value);

	if (m_Constraint)
		m_Constraint->OnConstrain(Property);

	m_pList->SetProperty(m_Key, Property);

	OnPropertyChanged();
}
