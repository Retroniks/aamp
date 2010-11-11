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

class FGTKListView;
class FGTKScrollBar;
class FGTKListViewItem;
class FGTKScrollBarVertical;

typedef FWeakPtr<FGTKListView> FGTKListViewWP;
typedef FSharedPtr<FGTKListView> FGTKListViewSP;
typedef FWeakPtr<FGTKListViewItem> FGTKListViewItemWP;
typedef FSharedPtr<FGTKListViewItem> FGTKListViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKListViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKListViewItem : public FGTKElement
{
	F_CLASS_DECLARE(FGTKListViewItem, FGTKElement);

public:
	FGTKListViewItem() : m_bSelectionAquired(false), m_bTryDragAndDrop(false) { }

	virtual bool		AcquireSelection();
	virtual void		ReleaseSelection();
	virtual void 		ConfirmSelection();
	virtual bool 		TryDragAndDrop(CDragAndDropSP&) { return false; }

	bool				OnMouseMove(const CMouse&);
	bool				OnMouseClick(const CMouse&, int Button);
	bool				OnMouseRelease(const CMouse&, int Button);
	void				OnGotFocus();
	void				OnLostFocus();

	bool				IsSelected() const;
	const FColor&		GetSelectionColor() const;

protected:
	FGTKListViewSP		GetListView() const;

protected:
	bool				m_bTryDragAndDrop;
	bool				m_bSelectionAquired;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKListViewItem_String
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKListViewItem_String : public FGTKListViewItem
{
public:
	FGTKListViewItem_String(const FString& Text, int iIcon = -1) : m_Text(Text), m_iIcon(iIcon) { }

	void OnPaint(FCanvas* pCanvas);

	void SetIcon(int iIcon)				{ m_iIcon = iIcon; }
	void SetText(const FString& Text)	{ m_Text = Text; }
	const FString& GetText()			{ return m_Text; }

private:
	int m_iIcon;
	FString m_Text;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKSelectEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKSelectEvent : public FGTKEvent
{
public:
	FGTKSelectEvent(FGTKElementSP Source, FGTKListViewItemSP SelectedItem) : FGTKEvent(Source), m_SelectedItem(SelectedItem) { }

	FGTKListViewItemSP GetSelectedItem() const { return m_SelectedItem; }

private:
	FGTKListViewItemSP m_SelectedItem;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKListView : public FGTKElement
{
	F_CLASS_DECLARE(FGTKListView, FGTKElement);

	typedef FSignal1<FGTKSelectEvent> CSignalSelect;

public:
	FGTKListView();
	~FGTKListView();

	void							OnCreate(FGTKSystem* pRoot);
	void							OnProperties(const FRegistry<>& );

	void							OnPaint(FCanvas* pCanvas);
	void							OnPaintHierarchy(FCanvas* pCanvas, ivec2);

	void							Select(const FGTKListViewItemSP&);

	void							Clear();
	void							AddItem(const FGTKListViewItemSP&);
	void							RemoveItem(const FGTKListViewItemSP&);
	void							RemoveItem(int iItem);

	void							SetSize(const ivec2&);
	void							SetTileSize(const ivec2&);
	void							SetHorizontalTiling(bool bTiling)				{ m_bHorizontalTiling = bTiling; }

	int								GetNumItems()							const	{ return m_Items.GetSize(); }
	FGTKListViewItemSP&				GetItem(int i)									{ return m_Items[i]; }
	const FGTKListViewItemSP&		GetItem(int i)							const	{ return m_Items[i]; }
	const ivec4&					GetDisplayArea()						const	{ return m_DisplayArea; }
	const FGTKListViewItemWP		GetSelectedItem()						const	{ return m_SelectedItem; }
	FGTKListViewItemWP				GetSelectedItem()								{ return m_SelectedItem; }
	FSharedPtr<FGTKScrollBar>		GetScrollBar();

	CSignalSelect					Signal_OnSelect;
	CSignalSelect					Signal_OnDeselect;

private:
	bool							OnMouseClick(const CMouse&, int);
	bool							OnMouseRelease(const CMouse&, int);
	bool							OnMouseWheel(const ivec2&, int Delta);
	void							OnMouseLeave(const CMouse&);
	void							OnChanged();

	ivec2							GetItemPosition(int Index);

private:
	bool							m_bButtonPressed;
	bool							m_bHorizontalTiling;

	int								m_nVerticalItems;
	int								m_nHorizontalItems;
	ivec2							m_TileSize;
	ivec4							m_DisplayArea;

	FGTKSkinPart					m_SkinPart;
	FArray<FGTKListViewItemSP>		m_Items;
	FSharedPtr<FGTKElement>			m_ItemLayer;
	FWeakPtr<FGTKListViewItem>		m_SelectedItem;
	FSharedPtr<FGTKScrollBarVertical> m_ScrollElement;
};

#endif
