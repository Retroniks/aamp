// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include "guirenderadapter.h"
#include "guitreeview.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CTreeView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTreeViewItem::CTreeViewItem(const CString &Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_bUnfolded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeViewItem::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TreeView");

	ivec4 ExpandRect;
	ivec4 ContractRect;

	Container.GetValue("Expand", ExpandRect);
	Container.GetValue("Contract", ContractRect);

	m_ExpandImage = CSkin::CImage(ExpandRect);
	m_ContractImage = CSkin::CImage(ContractRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeViewItem::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	ivec2 Position = ivec2(m_Indentation, 4);

	// Draw +/-
	if (m_Items.IsNotEmpty())
	{
		if (m_bUnfolded)
			m_ContractImage.Draw(m_pRenderAdapter, Position);
		else
			m_ExpandImage.Draw(m_pRenderAdapter, Position);
	}

	// Draw icon
	Position = GetIconOffset();

	if (IsSelected())
	{
		m_pRenderAdapter->SetTexture(m_pSkin->GetBlackTexture());
		m_pRenderAdapter->SetAdditiveColor(GetSelectionColor());
		m_pRenderAdapter->DrawRect(Position.x, Position.y, m_Size.x, m_Size.y, 0, 0, 0, 0);
		m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
	}

	m_pSkin->Draw16x16Icon(m_pRenderAdapter, Position, m_IconIndex);

	// Draw text
	Position = GetTextOffset();

	m_pRenderAdapter->DrawText(Font, Position, m_Text);
	m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTreeViewItem::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	CListViewItem::OnMouseClick(Mouse, Button);

	int x = m_Indentation;

	ivec2 MousePosition = Mouse.GetCursorPosition();
	ivec2 p = GetRelativePosition(MousePosition);

	if (p.x >= x && p.x < x + m_ExpandImage.GetWidth())
	{
		m_bUnfolded = !m_bUnfolded;
		RebuildItemList();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDblClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTreeViewItem::OnMouseDblClick(const NInputKit::CMouseController &Mouse, int Button)
{
	CListViewItem::OnMouseDblClick(Mouse, Button);

	m_bUnfolded = !m_bUnfolded;
	RebuildItemList();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeViewItem::RebuildItemList()
{
	TSharedPtr<CTreeView> Owner = m_Owner.Lock();

	if (Owner.IsValidPtr())
		Owner->RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetIconOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CTreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_ExpandImage.GetWidth() + 2, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CTreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTreeView::CTreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTreeView::~CTreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::Initialize()
{
	// Create listview
	m_ListView.Reset(new CListView);
	AddElement(m_ListView.StaticCast<CElement>());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
	m_ListView->SetHorizontalTiling(false);
	m_ListView->OnSelectSignal.Connect(new TSignalFunctor1<CSelectEvent>(OnSelectSignal));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::Clear()
{
	m_AllItems.ClearAndDeallocate();
	m_RootItems.ClearAndDeallocate();
	m_ListView->Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::AddItem(const CTreeViewItemSPtr &Item, CTreeViewItemSPtr Parent)
{
	Item->SetOwner(m_WeakThis.StaticCast<CTreeView>());

	if (Parent.IsValidPtr())
		Parent->m_Items.PushBack(Item);
	else
		m_RootItems.PushBack(Item);

	m_AllItems.PushBack(Item);

	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::RemoveItem(int Index)
{
	m_RootItems.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::RemoveItem(const CTreeViewItemSPtr &Parent, int Index)
{
	Parent->m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::RebuildItemList()
{
	m_ListView->Clear();

	for (int i = 0; i < m_RootItems.GetSize(); i++)
		RebuildItemList(m_RootItems[i], 0);

	// Remove expired items
	for (int i = m_AllItems.GetSize(); i--;)
	{
		if (m_AllItems[i].Expired())
			m_AllItems.RemoveAt(i);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::RebuildItemList(const CTreeViewItemSPtr &Item, int Indentation)
{
	Item->m_Indentation = Indentation * 8;
	m_ListView->AddItem(Item.StaticCast<CListViewItem>());

	if (Item->m_bUnfolded)
	{
		for (int i = 0; i < Item->m_Items.GetSize(); i++)
			RebuildItemList(Item->m_Items[i], Indentation + 1);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTreeView::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectedItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CTreeViewItemWPtr CTreeView::GetSelectedItem()
{
	return m_ListView->GetSelectedItem().StaticCast<CTreeViewItem>();
}
