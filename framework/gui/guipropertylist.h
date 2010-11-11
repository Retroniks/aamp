// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_PROPERTYLIST_H
#define FRAMEWORK_GTK_PROPERTYLIST_H

#include <framework/base/registry.h>
#include "guilistview.h"
#include "guisystem.h"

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
	FGTKPropertyListChangeEvent(FGTKElementSP Source, const FRegistryStr* pContainer, const FString& Key)
		: FGTKEvent(Source), m_pContainer(pContainer), m_Key(Key) { }

	const FString& GetKey() const				{ return m_Key; }
	const FRegistryStr& GetContainer() const	{ return *m_pContainer; }

private:
	FString m_Key;
	const FRegistryStr* m_pContainer;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKPropertyList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKPropertyList : public FGTKElement
{
	F_CLASS_DECLARE(FGTKPropertyList, FGTKElement);

	typedef FRegistryStr LContainer;
	typedef FSharedPtr<FGTKListView> LGTKListViewSP;
	typedef FSignal1<FGTKPropertyListChangeEvent> LSignalChange;

public:
	void OnCreate(FGTKSystem* pRoot);
	void OnProperties(const FRegistry<>& );

	void SetContainer(const LContainer& Template, const LContainer& Properties);
	void SetSize(const ivec2& Size);

	FGTKSkinPart& GetCellPart()					{ return m_SkinPart_Cell; }
	LGTKListViewSP& GetListView()				{ return m_ListView; }
	const LContainer& GetContainer() const		{ return m_Properties; }

	LSignalChange Signal_OnChange;

protected:
	virtual FGTKListViewItemSP CreatePropertyItem(FProperty*, const FString& Key, const FString& EditType, const FString& TemplateValue, bool bReadOnly);

private:
	LGTKListViewSP m_ListView;
	FGTKSkinPart m_SkinPart_Cell;
	LContainer m_Properties;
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
	virtual void OnPropertyChanged();
	virtual void OnChildFocusChanged(FGTKFocusEvent Event);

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

#endif
