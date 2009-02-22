// ----------------------------------------------------------------
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "guitreeview.h"

using namespace NFramework;
using namespace NGui;

FW_REGISTER_CLASS(CTreeView);

// ----------------------------------------------------------------
// Name:		CTreeViewItem
// Description: None
// ----------------------------------------------------------------
CTreeViewItem::CTreeViewItem(const CString &Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_bUnfolded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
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

	if (m_bSelected)
	{
		m_pRenderAdapter->SetTexture(m_pSkin->GetBlackTexture());
		m_pRenderAdapter->SetAdditiveColor(m_pSkin->GetSelectionColor());
		m_pRenderAdapter->DrawRect(Position.x, Position.y, m_Size.x, m_Size.y, 0, 0, 0, 0);
		m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
	}

	m_pSkin->Draw16x16Icon(m_pRenderAdapter, Position, m_IconIndex);

	// Draw text
	Position = GetTextOffset();

	m_pRenderAdapter->DrawText(Font, Position, m_Text);
	m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CTreeViewItem::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	CListViewItem::OnMouseDown(Mouse, Button);

	int x = m_Indentation;

	ivec2 MousePosition = Mouse.GetCursorPosition();
	ivec2 p = GetRelativePosition(MousePosition);

	//if (p.x >= x && p.x < x + m_ExpandImage.GetWidth())
	{
		m_bUnfolded = !m_bUnfolded;
		RebuildItemList();
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void CTreeViewItem::RebuildItemList()
{
	TSharedPtr<CTreeView> Owner = m_Owner.Lock();

	if (Owner)
		Owner->RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		GetIconOffset
// Description: None
// ----------------------------------------------------------------
ivec2 CTreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_ExpandImage.GetWidth() + 2, 0);
}

// ----------------------------------------------------------------
// Name:		GetTextOffset
// Description: None
// ----------------------------------------------------------------
ivec2 CTreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 3);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		CTreeView
// Description: None
// ----------------------------------------------------------------
CTreeView::CTreeView()
{
}

// ----------------------------------------------------------------
// Name:		CTreeView
// Description: None
// ----------------------------------------------------------------
CTreeView::~CTreeView()
{
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CTreeView::Initialize()
{
	// Create listview
	m_ListView.Reset(new CListView);
	AddElement(m_ListView.StaticCast<CElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CTreeView::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
	m_ListView->SetHorizontalTiling(false);
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CTreeView::Clear()
{
	m_ListView->Clear();
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CTreeView::AddItem(const CTreeViewItemSPtr &Item)
{
	Item->SetOwner(m_WeakThis.StaticCast<CTreeView>());

	m_Items.PushBack(Item);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CTreeView::AddItem(const CTreeViewItemSPtr &Parent, const CTreeViewItemSPtr &Item)
{
	Item->SetOwner(m_WeakThis.StaticCast<CTreeView>());

	Parent->m_Items.PushBack(Item);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CTreeView::RemoveItem(int Index)
{
	m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CTreeView::RemoveItem(const CTreeViewItemSPtr &Parent, int Index)
{
	Parent->m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void CTreeView::RebuildItemList()
{
	m_ListView->Clear();

	for (int i = 0; i < m_Items.GetSize(); i++)
		RebuildItemList(m_Items[i], 0);
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void CTreeView::RebuildItemList(const CTreeViewItemSPtr &Item, int Indentation)
{
	Item->m_Indentation = Indentation * 16;
	m_ListView->AddItem(Item.StaticCast<CListViewItem>());

	if (Item->m_bUnfolded)
	{
		for (int i = 0; i < Item->m_Items.GetSize(); i++)
			RebuildItemList(Item->m_Items[i], Indentation + 1);
	}
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void CTreeView::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ----------------------------------------------------------------
// Name:		GetSelectedItem
// Description: None
// ----------------------------------------------------------------
CTreeViewItemWPtr CTreeView::GetSelectedItem()
{
	return m_ListView->GetSelectedItem().StaticCast<CTreeViewItem>();
}
