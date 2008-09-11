// ----------------------------------------------------------------
// File: guilistview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_LISTVIEW
#define FRAMEWORK_GUI_LISTVIEW

#include <framework/base/propertycontainer.h>
#include "guidraganddrop.h"
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	class CGuiScrollBar;
	class CGuiVerticalScrollBar;

	// List Item
	class CGuiListViewItem : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiListViewItem, CGuiElement);

	public:
		CGuiListViewItem() : m_Selected(false), m_TryDragAndDrop(false) { }
		virtual ~CGuiListViewItem() { }

		virtual void 	SetSelected(bool Selected);
		virtual bool 	TryDragAndDrop(CGuiDragAndDropSPtr &) { return false; }

		bool			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		bool			OnMouseDown(const ivec2 &MousePosition, int Button);
		bool			OnMouseUp(const ivec2 &MousePosition, int Button);

		void			OnGotFocus()	{ SetSelected(true); }
		void			OnLostFocus()	{ SetSelected(false); }

	protected:
		bool			m_Selected;
		bool			m_TryDragAndDrop;
	};

	typedef TSharedPtr<CGuiListViewItem> CGuiListItemSPtr;

	// Item Layer
	class CGuiItemLayer : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiItemLayer, CGuiElement);

	public:
		void OnSelect(const CGuiListItemSPtr &);
	};

	// Select event
	class CGuiSelectEvent : public CGuiEvent
	{
	public:
		CGuiSelectEvent(CGuiElementSPtr Source, CGuiListItemSPtr SelectedItem) : CGuiEvent(Source), m_SelectedItem(SelectedItem) { }

		CGuiListItemSPtr GetSelectedItem() { return m_SelectedItem; }

	private:
		CGuiListItemSPtr m_SelectedItem;
	};

	// List View
	class CGuiListView : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiListView, CGuiElement);

		friend class CGuiItemLayer;

	public:
		CGuiListView();

		void						Initialize();
		void						SetProperties(const CPropertyContainer &);
		void						Draw();
		void						DrawHierarchy(ivec2 AbsolutePosition);

		void						Clear();
		void						AddItem(const CGuiListItemSPtr &);
		void						RemoveItem(int Index);

		void						SetSize(const ivec2 &Size);
		void						SetTileSize(const ivec2 &TileSize);
		int							GetNumItems()							const	{ return m_Items.GetSize(); }
		const CGuiListItemSPtr&		GetItem(int i)							const	{ return m_Items[i]; }
		const ivec4&				GetDisplayArea()						const	{ return m_DisplayArea; }
		TSharedPtr<CGuiScrollBar>	GetScrollBar();

		TSignal1<CGuiSelectEvent&>	SelectSignal;
		TSignal1<CGuiEvent>			DeselectSignal;

	private:
		bool						OnMouseDown(const ivec2 &, int);
		bool						OnMouseUp(const ivec2 &, int);
		bool						OnMouseWheel(const ivec2 &, int Delta);
		void						OnMouseLeave();
		void						OnChanged();
		void						OnSelect(const CGuiListItemSPtr &);

		ivec2						GetItemPosition(int Index);
		ivec2						GetItemAbsolutePosition(int Index);

	private:
		bool						m_Tiled;
		bool						m_ButtonPressed;

		int							m_NumVerticalItems;
		int							m_NumHorizontalItems;
		ivec2						m_TileSize;
		ivec4						m_DisplayArea;

		CGuiSkin::CImage			m_Image;
		TArray<CGuiListItemSPtr>	m_Items;
		TSharedPtr<CGuiItemLayer>	m_ItemLayer;
		TSharedPtr<CGuiVerticalScrollBar> m_ScrollElement;
	};
}

#endif
