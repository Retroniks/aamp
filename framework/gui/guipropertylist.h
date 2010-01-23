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

namespace NFramework
{
	class CCanvas;
	class CVariant;
	class CGTK_Skin;
	class CGTK_ListView;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_PropertyListChangeEvent
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_PropertyListChangeEvent : public CGTK_Event
	{
	public:
		CGTK_PropertyListChangeEvent(CGTK_ElementSP Source, const CRegistryStrKey *pContainer, const CString &Key)
			: CGTK_Event(Source), m_pContainer(pContainer), m_Key(Key) { }

		const CString& GetKey() const { return m_Key; }
		const CRegistryStrKey& GetContainer() const { return *m_pContainer; }

	private:
		CString m_Key;
		const CRegistryStrKey* m_pContainer;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_PropertyList
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_PropertyList : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_PropertyList, CGTK_Element);

		typedef CRegistryStrKey CContainer;
		typedef TSharedPtr<CGTK_ListView> CGTK_ListViewSP;
		typedef TSignal1<CGTK_PropertyListChangeEvent> CSignalChange;

	public:
		void				Initialize();
		void				SetProperties(const CRegistry &);
		void				SetContainer(const CContainer &Template, const CContainer &Properties);
		void				SetSize(const ivec2 &Size);

		CGTK_SkinPart&		GetCellPart()					{ return m_SkinPart_Cell; }
		CGTK_ListViewSP&	GetListView()					{ return m_ListView; }
		const CContainer&	GetContainer()			const	{ return m_PropertyContainer; }

		CSignalChange		Signal_OnChange;

	private:
		CGTK_ListViewItemSP	CreateVariantItem(const CString &Key, CVariant *, const CString &TemplateValue, bool bReadOnly);
		ivec2				GetItemPosition(int Index);
		ivec2				GetItemAbsolutePosition(int Index);

	private:
		CGTK_ListViewSP		m_ListView;
		CGTK_SkinPart		m_SkinPart_Cell;
		CContainer			m_PropertyContainer;
	};
}

#endif
