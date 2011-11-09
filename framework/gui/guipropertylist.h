// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/registry.h>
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
	FGTKPropertyListChangeEvent(FGTKElementSP Source, const FProperty* pProperty, const FString& Key)
		: FGTKEvent(Source), m_pProperty(pProperty), m_Key(Key) { }

	const FString& GetKey() const { return m_Key; }
	const FProperty* GetProperty() const { return m_pProperty; }

private:
	const FProperty* m_pProperty;
	FString m_Key;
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

	FGTKSkinPart& GetCellPart() { return m_SkinPart_Cell; }
	LGTKListViewSP& GetListView() { return m_ListView; }
	const FRegistryStr& GetProperties() const { return m_Properties; }

	LSignalChange Signal_OnChange;

protected:
	virtual FGTKListViewItemSP CreatePropertyItem(FProperty*, const FString& Key, const FString& EditType, const FString& TemplateValue, bool bReadOnly);

private:
	LGTKListViewSP m_ListView;
	FGTKSkinPart m_SkinPart_Cell;
	FRegistryStr m_Properties;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyItem : public FGTKListViewItem
{
	F_CLASS_DECLARE(FGTKPropertyItem, FGTKListViewItem);

public:
	FGTKPropertyItem(FGTKPropertyList* pOwner, const FString& Key, FProperty* pProperty, const FString& TemplateValue, bool bReadOnly = false);

	void OnPaint(FCanvas* pCanvas);
	bool OnMouseDblClick(const CMouse& Mouse, int Button);

protected:
	virtual void OnPropertyChanged(bool bDefaultValue);
	virtual void OnChildFocusChanged(FGTKFocusEvent Event);

	void IsChanged() const;
	void UpdateChangedFlag();

	FString GetValueAsString() const;
	int GetSeparatorPosition() const { return m_Size.x / 2; }

protected:
	FString m_Key;
	FString m_TemplateValue;
	FGTKPropertyList* m_pOwner;
	FProperty* m_pProperty;
	bool m_bChanged;
	bool m_bReadOnly;
};
