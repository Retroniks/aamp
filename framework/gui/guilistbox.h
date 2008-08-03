// ----------------------------------------------------------------
// File: guilistbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_LISTBOX
#define FRAMEWORK_GUI_LISTBOX

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CGuiSkin;
	class CGuiEventHandler;
	class CGuiRenderAdapter;
	class CGuiVerticalScrollBar;

	//
	// List Item
	//
	class CGuiListItem
	{
	public:
		virtual ~CGuiListItem() { }

		virtual void Draw(CGuiRenderAdapter *, const CGuiSkin *, const ivec2 &Position, const ivec2 &Size, bool Selected) pure;
	};

	class CGuiStringItem : public CGuiListItem
	{
	public:
		CGuiStringItem(const CString &String) : m_String(String) { }

		void			Draw(CGuiRenderAdapter *, const CGuiSkin *, const ivec2 &Position, const ivec2 &Size, bool Selected);

	private:
		CString m_String;
	};

	typedef TSharedPtr<CGuiListItem> CGuiListItemSPtr;

	//
	// List Box
	//
	class CGuiListBox : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiListBox, CGuiElement);

	public:
		CGuiListBox();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

		void			Clear();
		void			AddItem(const CGuiListItemSPtr &);
		void			RemoveItem(int Index);
		int				GetNumItems()												const	{ return m_Items.GetSize(); }
		const int&		GetSelectedItem()											const	{ return m_SelectedItem; }
		void			SetSelectedItem(int);
		void			SetTileSize(const ivec2 &TileSize)									{ m_TileSize = TileSize; }
		void			SetSize(const ivec2 &Size);

	private:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseLeave();
		void			OnChanged();

	private:
		bool			m_ButtonPressed;
		int				m_SelectedItem;
		ivec2			m_TileSize;
		ivec4			m_DisplayArea;

		CGuiSkin::CImage m_Image;
		TArray<CGuiListItemSPtr> m_Items;
		TSharedPtr<CGuiVerticalScrollBar> m_Scroll;
	};
}

#endif
