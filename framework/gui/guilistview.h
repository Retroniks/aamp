// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_LISTVIEW
#define FRAMEWORK_GUI_LISTVIEW

#include <framework/base/propertycontainer.h>
#include "guidraganddrop.h"
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	namespace NGui
	{
		class CListView;
		class CScrollBar;
		class CListViewItem;
		class CVerticalScrollBar;

		typedef TWeakPtr<CListViewItem> CListViewItemWPtr;
		typedef TSharedPtr<CListViewItem> CListViewItemSPtr;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CListViewItem
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CListViewItem : public CElement
		{
			F_RTC_DECLARE(CListViewItem, CElement);

		public:
			CListViewItem() : m_bSelectionAquired(false), m_bTryDragAndDrop(false) { }

			virtual bool		AcquireSelection();
			virtual void		ReleaseSelection();
			virtual void 		ConfirmSelection();
			virtual bool 		TryDragAndDrop(CDragAndDropSPtr &) { return false; }

			bool				OnMouseMove(const NInputKit::CMouseController &);
			bool				OnMouseClick(const NInputKit::CMouseController &, int Button);
			bool				OnMouseRelease(const NInputKit::CMouseController &, int Button);
			void				OnGotFocus();
			void				OnLostFocus();

			bool				IsSelected() const;
			ivec4				GetSelectionColor() const;

		protected:
			CListView*			GetListView();
			const CListView*	GetListView() const;

		protected:
			bool				m_bTryDragAndDrop;
			bool				m_bSelectionAquired;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CListViewStringItem
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CListViewStringItem : public CListViewItem
		{
		public:
			CListViewStringItem(const CString &Text, int iIcon = -1) : m_Text(Text), m_iIcon(iIcon) { }

			void Draw();

		private:
			int m_iIcon;
			CString m_Text;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CSelectEvent
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CSelectEvent : public CGuiEvent
		{
		public:
			CSelectEvent(CElementSPtr Source, CListViewItemSPtr SelectedItem) : CGuiEvent(Source), m_SelectedItem(SelectedItem) { }

			CListViewItemSPtr GetSelectedItem() const { return m_SelectedItem; }

		private:
			CListViewItemSPtr m_SelectedItem;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CListView
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CListView : public CElement
		{
			F_RTC_DECLARE(CListView, CElement);

		public:
			CListView();
			~CListView();

			void							Initialize();
			void							SetProperties(const CPropertyContainer &);

			void							Draw();
			void							DrawHierarchy(ivec2);

			void							Clear();
			void							AddItem(const CListViewItemSPtr &);
			void							RemoveItem(const CListViewItemSPtr &);
			void							RemoveItem(int Index);

			void							SetSize(const ivec2 &);
			void							SetTileSize(const ivec2 &);
			void							SetHorizontalTiling(bool bTiling)				{ m_bHorizontalTiling = bTiling; }

			int								GetNumItems()							const	{ return m_Items.GetSize(); }
			const CListViewItemSPtr&		GetItem(int i)							const	{ return m_Items[i]; }
			const ivec4&					GetDisplayArea()						const	{ return m_DisplayArea; }
			const CListViewItemWPtr			GetSelectedItem()						const	{ return m_SelectedItem; }
			CListViewItemWPtr				GetSelectedItem()								{ return m_SelectedItem; }
			TSharedPtr<CScrollBar>			GetScrollBar();

			void							OnSelect(const CListViewItemSPtr &);

			TSignal1<CSelectEvent>			OnSelectSignal;

		private:
			bool							OnMouseClick(const NInputKit::CMouseController &, int);
			bool							OnMouseRelease(const NInputKit::CMouseController &, int);
			bool							OnMouseWheel(const ivec2 &, int Delta);
			void							OnMouseLeave(const NInputKit::CMouseController &);
			void							OnChanged();

			ivec2							GetItemPosition(int Index);

		private:
			bool							m_bButtonPressed;
			bool							m_bHorizontalTiling;

			int								m_nVerticalItems;
			int								m_nHorizontalItems;
			ivec2							m_TileSize;
			ivec4							m_DisplayArea;

			CSkin::CImage					m_Image;
			TArray<CListViewItemSPtr>		m_Items;
			TSharedPtr<CElement>			m_ItemLayer;
			TSharedPtr<CVerticalScrollBar>	m_ScrollElement;
			TWeakPtr<CListViewItem>			m_SelectedItem;
		};
	}
}

#endif
