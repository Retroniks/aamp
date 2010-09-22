// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_PROPERTYLIST
#define FRAMEWORK_GTK_PROPERTYLIST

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

	const FString& GetKey() const { return m_Key; }
	const FRegistryStr& GetContainer() const { return *m_pContainer; }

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

	typedef FRegistryStr CContainer;
	typedef FSharedPtr<FGTKListView> FGTKListViewSP;
	typedef FSignal1<FGTKPropertyListChangeEvent> CSignalChange;

public:
	void				Initialize();
	void				SetProperties(const FRegistry<>& );
	void				SetContainer(const CContainer& Template, const CContainer& Properties);
	void				SetSize(const ivec2& Size);

	FGTKSkinPart&		GetCellPart()					{ return m_SkinPart_Cell; }
	FGTKListViewSP&		GetListView()					{ return m_ListView; }
	const CContainer&	GetContainer()			const	{ return m_PropertyContainer; }

	CSignalChange		Signal_OnChange;

private:
	FGTKListViewItemSP	CreatePropertyItem(const FString& Key, FProperty*, const FString& TemplateValue, bool bReadOnly);
	ivec2				GetItemPosition(int Index);
	ivec2				GetItemAbsolutePosition(int Index);

private:
	FGTKListViewSP		m_ListView;
	FGTKSkinPart		m_SkinPart_Cell;
	CContainer			m_PropertyContainer;
};

#endif
