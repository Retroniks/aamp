// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "guiroot.h"
#include "guievent.h"

class FGUIListView;
class FGUIScrollBar;
class FGUIListViewItem;
class FGUIScrollBarVertical;

typedef FWeakPtr<FGUIListView> FGUIListViewWP;
typedef FSharedPtr<FGUIListView> FGUIListViewSP;
typedef FWeakPtr<FGUIListViewItem> FGUIListViewItemWP;
typedef FSharedPtr<FGUIListViewItem> FGUIListViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIListViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIListViewItem : public FGUIElement
{
	F_CLASS_DECLARE(FGUIListViewItem, FGUIElement);

public:
	FGUIListViewItem() : m_bSelectionAquired(false), m_bTryDragAndDrop(false) { }

	virtual bool		AcquireSelection();
	virtual void		ReleaseSelection();
	virtual void 		ConfirmSelection();
	virtual bool 		TryDragAndDrop(CDragAndDropSP&) { return false; }

	bool				OnMouseMove(const FInputState&);
	bool				OnMouseClick(const FInputState&, int Button);
	bool				OnMouseRelease(const FInputState&, int Button);
	void				OnFocusGained();
	void				OnFocusLost();

	bool				IsSelected() const;
	const FColor128f&	GetSelectionColor() const;

protected:
	FGUIListViewSP		GetListView() const;

protected:
	bool				m_bTryDragAndDrop;
	bool				m_bSelectionAquired;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIListViewItem_String
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIListViewItem_String : public FGUIListViewItem
{
public:
	FGUIListViewItem_String(const FString& Text, int iIcon = -1) : m_Text(Text), m_iIcon(iIcon) { }

	void OnPaint(FCanvas* pCanvas);

	void SetIcon(int iIcon)				{ m_iIcon = iIcon; }
	void SetText(const FString& Text)	{ m_Text = Text; }
	const FString& GetText()			{ return m_Text; }

private:
	int m_iIcon;
	FString m_Text;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUISelectEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUISelectEvent : public FGUIEvent
{
public:
	FGUISelectEvent(FGUIElementSP Source, FGUIListViewItemSP SelectedItem) : FGUIEvent(Source), m_SelectedItem(SelectedItem) { }

	FGUIListViewItemSP GetSelectedItem() const { return m_SelectedItem; }

private:
	FGUIListViewItemSP m_SelectedItem;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUIListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIListView : public FGUIElement
{
	F_CLASS_DECLARE(FGUIListView, FGUIElement);

	typedef FSignal1<FGUISelectEvent> CSignalSelect;

public:
	FGUIListView();
	~FGUIListView();

	void							OnCreate(FGUIRoot* pRoot);
	void							OnProperties(const FPropertyTree<>& );

	void							OnPaint(FCanvas* pCanvas);
	void							OnPaintHierarchy(FCanvas* pCanvas, ivec2);

	void							Select(const FGUIListViewItemSP&);

	void							Clear();
	void							AddItem(const FGUIListViewItemSP&);
	void							RemoveItem(const FGUIListViewItemSP&);
	void							RemoveItem(int iItem);

	void							SetSize(const ivec2&);
	void							SetTileSize(const ivec2&);
	void							SetHorizontalTiling(bool bTiling)				{ m_bHorizontalTiling = bTiling; }

	int								GetNumItems()							const	{ return m_Items.GetLength(); }
	FGUIListViewItemSP&				GetItem(int i)									{ return m_Items[i]; }
	const FGUIListViewItemSP&		GetItem(int i)							const	{ return m_Items[i]; }
	const ivec4&					GetDisplayArea()						const	{ return m_DisplayArea; }
	const FGUIListViewItemWP		GetSelectedItem()						const	{ return m_SelectedItem; }
	FGUIListViewItemWP				GetSelectedItem()								{ return m_SelectedItem; }
	FSharedPtr<FGUIScrollBar>		GetScrollBar();

	CSignalSelect					m_Signal_OnSelect;
	CSignalSelect					m_Signal_OnDeselect;

private:
	bool							OnMouseClick(const FInputState&, int);
	bool							OnMouseRelease(const FInputState&, int);
	bool							OnMouseWheel(const FInputState&, int Delta);
	void							OnMouseLeave(const FInputState&);
	void							OnChanged();

	ivec2							GetItemPosition(int Index);

private:
	bool							m_bButtonPressed;
	bool							m_bHorizontalTiling;

	int								m_nVerticalItems;
	int								m_nHorizontalItems;
	ivec2							m_TileSize;
	ivec4							m_DisplayArea;

	FGUISkinPart					m_SkinPart;
	FArray<FGUIListViewItemSP>		m_Items;
	FSharedPtr<FGUIElement>			m_ItemLayer;
	FWeakPtr<FGUIListViewItem>		m_SelectedItem;
	FSharedPtr<FGUIScrollBarVertical> m_ScrollElement;
};
