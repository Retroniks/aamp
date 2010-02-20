// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guitreeview.h"

using namespace NFramework;


F_CLASS_REGISTER(CGTK_TreeView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_TreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CDragAndDrop_TreeViewItem : public CGTK_DragAndDrop
{
	F_CLASS_DECLARE(CDragAndDrop_TreeViewItem, CGTK_DragAndDrop);

public:
	CDragAndDrop_TreeViewItem(const CGTK_TreeViewItemWP &TreeViewItem)
	{
		m_Item = TreeViewItem;
	}

	void Draw(CCanvas *pCanvas, const CGTK_Skin *pSkin, const ivec2 &Position)
	{
		pCanvas->SetTranslation(Position);
		m_Item.Lock()->Draw();
	}

	CGTK_TreeViewItemWP m_Item;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_TreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_TreeViewItem::CGTK_TreeViewItem(const CString &Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_bUnfolded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeViewItem::Initialize()
{
	const CRegistry &Container = m_pSkin->GetElementContainer("TreeView");

	ivec4 ExpandRect;
	ivec4 ContractRect;

	Container.GetValue("Expand", ExpandRect);
	Container.GetValue("Contract", ContractRect);

	m_SkinPart_Expand = CGTK_SkinPart(ExpandRect);
	m_SkinPart_Contract = CGTK_SkinPart(ContractRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeViewItem::Draw()
{
	CFont *pFont = m_pSkin->GetFont(GTK_FNT_DEFAULT);

	ivec2 Position = ivec2(m_Indentation, 4);

	// Draw +/-
	if (m_Items.IsNotEmpty())
	{
		if (m_bUnfolded)
			m_pSkin->Draw(m_pCanvas, m_SkinPart_Contract, Position);
		else
			m_pSkin->Draw(m_pCanvas, m_SkinPart_Expand, Position);
	}

	// Draw icon
	Position = GetIconOffset();

	if (IsSelected())
	{
		m_pCanvas->DrawRect(CCanvasRect(Position, m_Size), GetSelectionColor());
	}

	m_pSkin->Draw16x16Icon(m_pCanvas, Position, m_IconIndex);

	// Draw text
	Position = GetTextOffset();

	m_pCanvas->DrawText(pFont, Position, COLOR_BLACK, m_Text);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TryDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_TreeViewItem::TryDragAndDrop(CDragAndDropSP &rDragAndDrop)
{
	rDragAndDrop.Reset(FNew CDragAndDrop_TreeViewItem(m_This));
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_TreeViewItem::OnMouseClick(const CMouse &Mouse, int Button)
{
	CGTK_ListViewItem::OnMouseClick(Mouse, Button);

	int x = m_Indentation;

	ivec2 MousePosition = Mouse.GetCursorPosition();
	ivec2 p = GetRelativePosition(MousePosition);

	if (p.x >= x && p.x < x + m_SkinPart_Expand.GetWidth())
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
bool CGTK_TreeViewItem::OnMouseDblClick(const CMouse &Mouse, int Button)
{
	CGTK_ListViewItem::OnMouseDblClick(Mouse, Button);

	m_bUnfolded = !m_bUnfolded;
	RebuildItemList();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeViewItem::RebuildItemList()
{
	TSharedPtr<CGTK_TreeView> Owner = m_Owner.Lock();

	if (Owner.IsValidPtr())
		Owner->RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetIconOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CGTK_TreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_SkinPart_Expand.GetWidth() + 2, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CGTK_TreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_TreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_TreeView::CGTK_TreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_TreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_TreeView::~CGTK_TreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::Initialize()
{
	// Create listview
	m_ListView.Reset(FNew CGTK_ListView);
	AddElement(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	m_ListView->SetProperties(Reg.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
	m_ListView->SetHorizontalTiling(false);

	m_ListView->Signal_OnSelect.AddListener(FNew TSignalFunction1<CGTK_SelectEvent>(Signal_OnSelect));
	m_ListView->Signal_OnDeselect.AddListener(FNew TSignalFunction1<CGTK_SelectEvent>(Signal_OnDeselect));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::Clear()
{
	m_AllItems.ClearAndDeallocate();
	m_RootItems.ClearAndDeallocate();
	m_ListView->Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::AddItem(const CGTK_TreeViewItemSP &Item, CGTK_TreeViewItemSP Parent)
{
	Item->SetOwner(m_This.Lock());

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
void CGTK_TreeView::RemoveItem(int Index)
{
	m_RootItems.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::RemoveItem(const CGTK_TreeViewItemSP &Parent, int Index)
{
	Parent->m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::RebuildItemList()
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
void CGTK_TreeView::RebuildItemList(const CGTK_TreeViewItemSP &Item, int Indentation)
{
	Item->m_Indentation = Indentation * 8;
	m_ListView->AddItem(Item);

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
void CGTK_TreeView::SetSize(const ivec2 &Size)
{
	CGTK_Element::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectedItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_TreeViewItemWP CGTK_TreeView::GetSelectedItem()
{
	return m_ListView->GetSelectedItem();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_TreeView::Select(const CGTK_TreeViewItemSP &Item)
{
	m_ListView->Select(Item);
}
