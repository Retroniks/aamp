// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/property.h>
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
	FGTKPropertyListChangeEvent(FGTKElementSP Source, const FRegistryStr& Properties)
		: FGTKEvent(Source), m_pProperties(&Properties) { }

	const FRegistryStr& GetProperties() const { return *m_pProperties; }

private:
	const FRegistryStr* m_pProperties;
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
	void OnProperties(const FRegistry<>& );

	void SetSize(const ivec2& Size);
	void SetProperties(const FRegistryStr& Template, const FRegistryStr& Properties);

	void SetProperty(const FString& Key, const FProperty& Property);
	void ResetProperty(const FString& Key);
	const FProperty& GetProperty(const FString& Key);

	FGTKSkinPart& GetCellPart() { return m_SkinPart_Cell; }
	LGTKListViewSP& GetListView() { return m_ListView; }
	const FRegistryStr& GetProperties() const { return m_Properties; }

	LSignalChange m_Signal_OnChange;

protected:
	virtual FGTKListViewItemSP CreatePropertyItem(const FString& Key, const FProperty& Property, const FString& EditType, bool bReadOnly);

private:
	LGTKListViewSP m_ListView;
	FGTKSkinPart m_SkinPart_Cell;
	FRegistryStr m_Properties;
	FRegistryStr m_TemplateProperties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem : public FGTKListViewItem
{
	F_CLASS_DECLARE(FGTKPropertyItem, FGTKListViewItem);

public:
	FGTKPropertyItem(FGTKPropertyList* pOwner, const FString& Key, bool bReadOnly = false);

	void OnPaint(FCanvas* pCanvas);
	bool OnMouseDblClick(const FInputState& InputState, int Button);

protected:
	virtual void OnPropertyValueChanged() { }
	virtual void OnChildFocusChanged(FGTKFocusEvent Event);

	bool IsPropertyChanged() const;
	FString GetPropertyValueString() const;
	void ResetPropertyValue();
	template <typename T> void GetPropertyValue(T& rValue);
	template <typename T> void SetPropertyValue(const T& Value);

	int GetSeparatorPosition() const { return m_Size.x / 2; }

	bool IsReadOnly() const { return m_bReadOnly; }

private:
	FString m_Key;
	FGTKPropertyList* m_pList;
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

	m_pList->SetProperty(m_Key, Property);

	OnPropertyValueChanged();
}
