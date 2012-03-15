// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_treeview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "gui_treeview.h"

F_CLASS_REGISTER(FGUITreeView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUITreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUIDragAndDrop_TreeViewItem : public FGUIDragAndDrop
{
	F_CLASS_DECLARE(FGUIDragAndDrop_TreeViewItem, FGUIDragAndDrop);

public:
	FGUIDragAndDrop_TreeViewItem(const FGUITreeViewItemWP& TreeViewItem)
	{
		m_Item = TreeViewItem;
	}

	void OnPaint(FCanvas* pCanvas, const FGUISkin* pSkin, const ivec2& Position)
	{
		pCanvas->SetTranslation(Position);
		m_Item.Lock()->OnPaint(pCanvas);
	}

	FGUITreeViewItemWP m_Item;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUITreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUITreeViewItem::FGUITreeViewItem(const FString& Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_bUnfolded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeViewItem::OnCreate(FGUIRoot* pRoot)
{
	FGUIListViewItem::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("TreeView");

	ivec4 ExpandRect;
	ivec4 ContractRect;

	Properties.GetValue("Expand", ExpandRect);
	Properties.GetValue("Contract", ContractRect);

	m_SkinPart_Expand = FGUISkinPart(ExpandRect);
	m_SkinPart_Contract = FGUISkinPart(ContractRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeViewItem::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = GetDefaultFont();

	ivec2 Position = ivec2(m_Indentation, 4);

	// Paint +/-
	if (m_Items.IsNonEmpty())
	{
		if (m_bUnfolded)
			m_pSkin->Paint(pCanvas, m_SkinPart_Contract, Position);
		else
			m_pSkin->Paint(pCanvas, m_SkinPart_Expand, Position);
	}

	// Paint icon
	Position = GetIconOffset();

	if (IsSelected())
	{
		pCanvas->PaintRect(FCanvasRect(Position, m_Size), GetSelectionColor());
	}

	m_pSkin->PaintIcon16(pCanvas, Position, m_IconIndex);

	// Paint text
	Position = GetTextOffset();

	pCanvas->PaintText(pFont, Position, m_pSkin->GetColor(F_GUI_COLOR_TEXT), m_Text, GetDefaultFontSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TryDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUITreeViewItem::TryDragAndDrop(FDragAndDropSP& rDragAndDrop)
{
	rDragAndDrop.Reset(FNew FGUIDragAndDrop_TreeViewItem(m_This));
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUITreeViewItem::OnMouseClick(const FInputState& InputState, int Button)
{
	FGUIListViewItem::OnMouseClick(InputState, Button);

	int x = m_Indentation;

	ivec2 MousePosition = InputState.GetMousePosition();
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
bool FGUITreeViewItem::OnMouseDblClick(const FInputState& InputState, int Button)
{
	FGUIListViewItem::OnMouseDblClick(InputState, Button);

	m_bUnfolded = !m_bUnfolded;
	RebuildItemList();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeViewItem::RebuildItemList()
{
	FSharedPtr<FGUITreeView> Owner = m_Owner.Lock();

	if (Owner)
		Owner->RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetIconOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGUITreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_SkinPart_Expand.GetWidth() + 2, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGUITreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUITreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUITreeView::FGUITreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUITreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUITreeView::~FGUITreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	// Create listview
	m_ListView.Reset(FNew FGUIListView);
	AddChild(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	m_ListView->OnProperties(Properties.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
	m_ListView->SetHorizontalTiling(false);

	m_ListView->m_Signal_OnSelect.AddListener(FNew FSignalFunction1<FGUISelectEvent>(m_Signal_OnSelect));
	m_ListView->m_Signal_OnDeselect.AddListener(FNew FSignalFunction1<FGUISelectEvent>(m_Signal_OnDeselect));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::Clear()
{
	m_AllItems.ClearAndDeallocate();
	m_RootItems.ClearAndDeallocate();
	m_ListView->Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::AddItem(const FGUITreeViewItemSP& Item, FGUITreeViewItemSP Parent)
{
	Item->SetOwner(m_This.Lock());

	if (Parent)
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
void FGUITreeView::RemoveItem(int Index)
{
	m_RootItems.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::RemoveItem(const FGUITreeViewItemSP& Parent, int Index)
{
	Parent->m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::RebuildItemList()
{
	m_ListView->Clear();

	for (int i = 0; i < m_RootItems.GetLength(); i++)
		RebuildItemList(m_RootItems[i], 0);

	// Remove expired items
	for (int i = m_AllItems.GetLength(); i--;)
	{
		if (!m_AllItems[i].Lock())
			m_AllItems.RemoveAt(i);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::RebuildItemList(const FGUITreeViewItemSP& Item, int Indentation)
{
	Item->m_Indentation = Indentation * 8;
	m_ListView->AddItem(Item);

	if (Item->m_bUnfolded)
	{
		for (int i = 0; i < Item->m_Items.GetLength(); i++)
			RebuildItemList(Item->m_Items[i], Indentation + 1);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::SetSize(const ivec2& Size)
{
	FGUIElement::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectedItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUITreeViewItemWP FGUITreeView::GetSelectedItem()
{
	return m_ListView->GetSelectedItem();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUITreeView::Select(const FGUITreeViewItemSP& Item)
{
	m_ListView->Select(Item);
}
