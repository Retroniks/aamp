// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guilistview.h"
#include "guiroot.h"

class FCanvas;
class FProperty;
class FGTKSkin;
class FGTKListView;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyListChangeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyListChangeEvent : public FGTKEvent
{
public:
	FGTKPropertyListChangeEvent(FGTKElementSP Source, const FPropertyTreeStringKey& Properties)
		: FGTKEvent(Source), m_pProperties(&Properties) { }

	const FPropertyTreeStringKey& GetProperties() const { return *m_pProperties; }

private:
	const FPropertyTreeStringKey* m_pProperties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyList : public FGTKElement
{
	F_CLASS_DECLARE(FGTKPropertyList, FGTKElement);

	typedef FSharedPtr<FGTKListView> LGTKListViewSP;
	typedef FSignal1<FGTKPropertyListChangeEvent> LSignalChange;

public:
	void OnCreate(FGTKRoot* pRoot);
	void OnProperties(const FPropertyTree<>& );

	void SetSize(const ivec2& Size);
	void SetProperties(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& Properties);

	void SetProperty(const FString& Key, const FProperty& Property);
	void ResetProperty(const FString& Key);
	const FProperty& GetProperty(const FString& Key);

	FGTKSkinPart& GetCellPart() { return m_SkinPart_Cell; }
	LGTKListViewSP& GetListView() { return m_ListView; }
	const FPropertyTreeStringKey& GetProperties() const { return m_Properties; }

	LSignalChange m_Signal_OnChange;

protected:
	virtual FGTKListViewItemSP CreatePropertyItem(const FPropertyTreeStringKey&);

private:
	LGTKListViewSP m_ListView;
	FGTKSkinPart m_SkinPart_Cell;
	FPropertyTreeStringKey m_Properties;
	FPropertyTreeStringKey m_TemplateProperties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyConstraint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyConstraint : public FClass
{
	F_CLASS_DECLARE(FGTKPropertyConstraint, FClass);

public:
	virtual bool OnCreate(const FPropertyTreeStringKey& Template, FProperty::LType PropertyType) pure;
	virtual void OnConstrain(FProperty& rProperty) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem : public FGTKListViewItem
{
	F_CLASS_DECLARE(FGTKPropertyItem, FGTKListViewItem);

public:
	virtual void CreateProperty(FGTKPropertyList* pOwner, const FString& Key, FProperty::LType Type, const FPropertyTreeStringKey& Template, bool bReadOnly);

	virtual void OnPaint(FCanvas* pCanvas);
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button);

	void SetConstraint(const FSharedPtr<FGTKPropertyConstraint>& Constraint) { m_Constraint = Constraint; }

protected:
	virtual void OnPropertyChanged() { }
	virtual void OnChildFocusChanged(FGTKFocusEvent Event);

	void ResetProperty();
	bool IsPropertyChanged() const;
	void SetPropertyValueFromString(const FString& Value);
	FString GetPropertyValueAsString() const;

	template <typename T> void GetPropertyValue(T& rValue);
	template <typename T> void SetPropertyValue(const T& Value);

	bool IsReadOnly() const { return m_bReadOnly; }
	int GetSeparatorX() const { return m_Size.x / 2; }

private:
	FString m_Key;
	FProperty::LType m_Type;
	
	FGTKPropertyList* m_pList;
	
	FSharedPtr<FGTKPropertyConstraint> m_Constraint;

	bool m_bReadOnly;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPropertyValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGTKPropertyItem::GetPropertyValue(T& rValue)
{
	m_pList->GetProperty(m_Key).GetValue(rValue);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPropertyValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FGTKPropertyItem::SetPropertyValue(const T& Value)
{
	FProperty Property;
	Property.SetValue(Value);

	if (m_Constraint)
		m_Constraint->OnConstrain(Property);

	m_pList->SetProperty(m_Key, Property);

	OnPropertyChanged();
}
