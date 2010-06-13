// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_LISTVIEW
#define FRAMEWORK_GTK_LISTVIEW

#include <framework/base/registry.h>
#include "guisystem.h"
#include "guievent.h"

class CGTK_ListView;
class CGTK_ScrollBar;
class CGTK_ListViewItem;
class CGTK_VerticalScrollBar;

typedef FWeakPtr<CGTK_ListView> CGTK_ListViewWP;
typedef FSharedPtr<CGTK_ListView> CGTK_ListViewSP;
typedef FWeakPtr<CGTK_ListViewItem> CGTK_ListViewItemWP;
typedef FSharedPtr<CGTK_ListViewItem> CGTK_ListViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ListViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ListViewItem : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_ListViewItem, CGTK_Element);

public:
	CGTK_ListViewItem() : m_bSelectionAquired(false), m_bTryDragAndDrop(false) { }

	virtual bool		AcquireSelection();
	virtual void		ReleaseSelection();
	virtual void 		ConfirmSelection();
	virtual bool 		TryDragAndDrop(CDragAndDropSP &) { return false; }

	bool				OnMouseMove(const CMouse &);
	bool				OnMouseClick(const CMouse &, int Button);
	bool				OnMouseRelease(const CMouse &, int Button);
	void				OnGotFocus();
	void				OnLostFocus();

	bool				IsSelected() const;
	const FColor&		GetSelectionColor() const;

protected:
	CGTK_ListViewSP		GetListView() const;

protected:
	bool				m_bTryDragAndDrop;
	bool				m_bSelectionAquired;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ListViewItem_String
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ListViewItem_String : public CGTK_ListViewItem
{
public:
	CGTK_ListViewItem_String(const FString &Text, int iIcon = -1) : m_Text(Text), m_iIcon(iIcon) { }

	void OnPaint(FCanvas* pCanvas);

	void SetIcon(int iIcon)				{ m_iIcon = iIcon; }
	void SetText(const FString &Text)	{ m_Text = Text; }
	const FString& GetText()			{ return m_Text; }

private:
	int m_iIcon;
	FString m_Text;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_SelectEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_SelectEvent : public CGTK_Event
{
public:
	CGTK_SelectEvent(CGTK_ElementSP Source, CGTK_ListViewItemSP SelectedItem) : CGTK_Event(Source), m_SelectedItem(SelectedItem) { }

	CGTK_ListViewItemSP GetSelectedItem() const { return m_SelectedItem; }

private:
	CGTK_ListViewItemSP m_SelectedItem;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_ListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_ListView : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_ListView, CGTK_Element);

	typedef FSignal1<CGTK_SelectEvent> CSignalSelect;

public:
	CGTK_ListView();
	~CGTK_ListView();

	void							Initialize();
	void							SetProperties(const FRegistry<> &);

	void							OnPaint(FCanvas* pCanvas);
	void							OnPainHierarchy(FCanvas* pCanvas, ivec2);

	void							Select(const CGTK_ListViewItemSP &);

	void							Clear();
	void							AddItem(const CGTK_ListViewItemSP &);
	void							RemoveItem(const CGTK_ListViewItemSP &);
	void							RemoveItem(int iItem);

	void							SetSize(const ivec2 &);
	void							SetTileSize(const ivec2 &);
	void							SetHorizontalTiling(bool bTiling)				{ m_bHorizontalTiling = bTiling; }

	int								GetNumItems()							const	{ return m_Items.GetSize(); }
	CGTK_ListViewItemSP&			GetItem(int i)									{ return m_Items[i]; }
	const CGTK_ListViewItemSP&		GetItem(int i)							const	{ return m_Items[i]; }
	const ivec4&					GetDisplayArea()						const	{ return m_DisplayArea; }
	const CGTK_ListViewItemWP		GetSelectedItem()						const	{ return m_SelectedItem; }
	CGTK_ListViewItemWP				GetSelectedItem()								{ return m_SelectedItem; }
	FSharedPtr<CGTK_ScrollBar>		GetScrollBar();

	CSignalSelect					Signal_OnSelect;
	CSignalSelect					Signal_OnDeselect;

private:
	bool							OnMouseClick(const CMouse &, int);
	bool							OnMouseRelease(const CMouse &, int);
	bool							OnMouseWheel(const ivec2 &, int Delta);
	void							OnMouseLeave(const CMouse &);
	void							OnChanged();

	ivec2							GetItemPosition(int Index);

private:
	bool							m_bButtonPressed;
	bool							m_bHorizontalTiling;

	int								m_nVerticalItems;
	int								m_nHorizontalItems;
	ivec2							m_TileSize;
	ivec4							m_DisplayArea;

	CGTK_SkinPart					m_SkinPart;
	FArray<CGTK_ListViewItemSP>		m_Items;
	FSharedPtr<CGTK_Element>		m_ItemLayer;
	FWeakPtr<CGTK_ListViewItem>		m_SelectedItem;
	FSharedPtr<CGTK_VerticalScrollBar> m_ScrollElement;
};

#endif
