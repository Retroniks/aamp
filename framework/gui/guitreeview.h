// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_TREEVIEW
#define FRAMEWORK_GTK_TREEVIEW

#include <framework/base/registry.h>
#include "guilistview.h"
#include "guisystem.h"
#include "guievent.h"

class FCanvas;

class FGTKSkin;
class FGTKScrollBar;
class FGTKTreeView;
class FGTKTreeViewItem;
class FGTKScrollBarVertical;

typedef FWeakPtr<FGTKTreeView> FGTKTreeViewWP;
typedef FSharedPtr<FGTKTreeView> FGTKTreeViewSP;
typedef FWeakPtr<FGTKTreeViewItem> FGTKTreeViewItemWP;
typedef FSharedPtr<FGTKTreeViewItem> FGTKTreeViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKTreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKTreeViewItem : public FGTKListViewItem
{
	F_CLASS_DECLARE(FGTKTreeViewItem, FGTKListViewItem);

	friend class FGTKTreeView;

public:
	FGTKTreeViewItem(const FString& Text, int IconIndex);

	void						OnCreate(FGTKSystem* pRoot);
	void						OnPaint(FCanvas* pCanvas);

	bool						TryDragAndDrop(CDragAndDropSP&);

	bool						OnMouseClick(const CMouse&, int Button);
	bool						OnMouseDblClick(const CMouse&, int Button);

	void						SetText(const FString& Text)				{ m_Text = Text; }
	void						SetOwner(const FGTKTreeViewWP& Owner)		{ m_Owner = Owner; }
	void						SetUnfolded(bool bUnfolded)					{ m_bUnfolded = bUnfolded; }

	const FString&				GetText() const								{ return m_Text; }
	ivec2						GetIconOffset() const;
	ivec2						GetTextOffset() const;
	bool						IsUnfolded() const							{ return m_bUnfolded; }

private:
	void						RebuildItemList();

private:
	bool						m_bUnfolded;
	int							m_IconIndex;
	int							m_Indentation;

	FString						m_Text;
	FGTKSkinPart				m_SkinPart_Expand;
	FGTKSkinPart				m_SkinPart_Contract;
	FWeakPtr<FGTKTreeView> 		m_Owner;
	FArray<FGTKTreeViewItemSP>	m_Items;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKTreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKTreeView : public FGTKElement
{
	F_CLASS_DECLARE(FGTKTreeView, FGTKElement);

	typedef FSharedPtr<FGTKListView> CListViewSP;
	typedef FSignal1<FGTKSelectEvent> CSignalSelect;
	typedef const FArray<FGTKTreeViewItemWP> CTreeViewItemConstArray;

public:
	FGTKTreeView();
	~FGTKTreeView();

	void						OnCreate(FGTKSystem* pRoot);
	void						OnProperties(const FRegistry<>& );

	void						Clear();
	void						Select(const FGTKTreeViewItemSP&);
	void						RebuildItemList();

	void						AddItem(const FGTKTreeViewItemSP& Item, FGTKTreeViewItemSP Parent = FGTKTreeViewItemSP());
	void						RemoveItem(int Index);
	void						RemoveItem(const FGTKTreeViewItemSP& Parent, int Index);

	void						SetSize(const ivec2& Size);

	FGTKTreeViewItemWP			GetSelectedItem();
	CTreeViewItemConstArray&	GetItemArray() const { return m_AllItems; }

	CSignalSelect				Signal_OnSelect;
	CSignalSelect				Signal_OnDeselect;

private:
	void						RebuildItemList(const FGTKTreeViewItemSP&, int Indentation);

private:
	CListViewSP					m_ListView;
	FArray<FGTKTreeViewItemSP>	m_RootItems;
	FArray<FGTKTreeViewItemWP>	m_AllItems;
};

#endif
