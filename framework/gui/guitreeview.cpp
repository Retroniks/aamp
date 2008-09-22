// ----------------------------------------------------------------
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guitreeview.h"

using namespace NFramework;

REGISTER_CLASS(CGuiTreeView);

// ----------------------------------------------------------------
// Name:		CGuiTreeViewItem
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTreeViewItem::CGuiTreeViewItem(const CString &Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_Expanded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeViewItem::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TreeView");

	ivec4 ExpandRect;
	ivec4 ContractRect;

	Container.GetValue("Expand", ExpandRect);
	Container.GetValue("Contract", ContractRect);

	m_ExpandImage = CGuiSkin::CImage(ExpandRect);
	m_ContractImage = CGuiSkin::CImage(ContractRect);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeViewItem::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont("Regular");

	ivec2 Position = ivec2(m_Indentation, 4);

	// Draw +/-
	if (m_Items.IsNotEmpty())
	{
		if (m_Expanded)
			m_ContractImage.Draw(m_pRenderAdapter, Position);
		else
			m_ExpandImage.Draw(m_pRenderAdapter, Position);
	}

	// Draw icon
	Position = GetIconOffset();

	if (m_Selected)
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
bool NFramework::CGuiTreeViewItem::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	CGuiListViewItem::OnMouseDown(MousePosition, Button);

	int x = m_Indentation;
	ivec2 p = GetRelativePosition(MousePosition);

	if (p.x >= x && p.x < x + m_ExpandImage.GetWidth())
	{
		m_Expanded = !m_Expanded;
		RebuildItemList();
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeViewItem::RebuildItemList()
{
	TSharedPtr<CGuiTreeView> Owner = m_Owner.Lock();

	if (Owner)
		Owner->RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		GetIconOffset
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiTreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_ExpandImage.GetWidth() + 2, 0);
}

// ----------------------------------------------------------------
// Name:		GetTextOffset
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiTreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 3);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		CGuiTreeView
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTreeView::CGuiTreeView()
{
}

// ----------------------------------------------------------------
// Name:		CGuiTreeView
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiTreeView::~CGuiTreeView()
{
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::Initialize()
{
	// Create listview
	m_ListView.Reset(new CGuiListView);
	AddElement(m_ListView.StaticCast<CGuiElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	m_ListView->SetProperties(p.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTiled(false);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::Clear()
{
	m_ListView->Clear();
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::AddItem(const CGuiTreeViewItemSPtr &Item)
{
	Item->SetOwner(m_WeakThis.StaticCast<CGuiTreeView>());

	m_Items.InsertLast(Item);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::AddItem(const CGuiTreeViewItemSPtr &Parent, const CGuiTreeViewItemSPtr &Item)
{
	Item->SetOwner(m_WeakThis.StaticCast<CGuiTreeView>());

	Parent->m_Items.InsertLast(Item);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::RemoveItem(int Index)
{
	m_Items.EraseAt(Index);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::RemoveItem(const CGuiTreeViewItemSPtr &Parent, int Index)
{
	Parent->m_Items.EraseAt(Index);
	RebuildItemList();
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::RebuildItemList()
{
	m_ListView->Clear();

	for (int i = 0; i < m_Items.GetSize(); i++)
		RebuildItemList(m_Items[i], 0);
}

// ----------------------------------------------------------------
// Name:		RebuildItemList
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiTreeView::RebuildItemList(const CGuiTreeViewItemSPtr &Item, int Indentation)
{
	Item->m_Indentation = Indentation * 16;
	m_ListView->AddItem(Item.StaticCast<CGuiListViewItem>());

	if (Item->m_Expanded)
	{
		for (int i = 0; i < Item->m_Items.GetSize(); i++)
			RebuildItemList(Item->m_Items[i], Indentation + 1);
	}
}
