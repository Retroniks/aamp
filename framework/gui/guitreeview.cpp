// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guitreeview.h"

F_CLASS_REGISTER(FGTKTreeView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKTreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKDragAndDrop_TreeViewItem : public FGTKDragAndDrop
{
	F_CLASS_DECLARE(FGTKDragAndDrop_TreeViewItem, FGTKDragAndDrop);

public:
	FGTKDragAndDrop_TreeViewItem(const FGTKTreeViewItemWP& TreeViewItem)
	{
		m_Item = TreeViewItem;
	}

	void OnPaint(FCanvas* pCanvas, const FGTKSkin* pSkin, const ivec2& Position)
	{
		pCanvas->SetTranslation(Position);
		m_Item.Lock()->OnPaint(pCanvas);
	}

	FGTKTreeViewItemWP m_Item;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKTreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKTreeViewItem::FGTKTreeViewItem(const FString& Text, int IconIndex) : m_Text(Text), m_IconIndex(IconIndex)
{
	m_bUnfolded = false;
	m_IconIndex = IconIndex;
	m_Indentation = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeViewItem::OnCreate(FGTKRoot* pRoot)
{
	FGTKListViewItem::OnCreate(pRoot);

	const FPropertyTree<>& Properties = m_pSkin->GetElementProperties("TreeView");

	ivec4 ExpandRect;
	ivec4 ContractRect;

	Properties.GetValue("Expand", ExpandRect);
	Properties.GetValue("Contract", ContractRect);

	m_SkinPart_Expand = FGTKSkinPart(ExpandRect);
	m_SkinPart_Contract = FGTKSkinPart(ContractRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeViewItem::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = GetDefaultFont();

	ivec2 Position = ivec2(m_Indentation, 4);

	// Paint +/-
	if (m_Items.IsNotEmpty())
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

	pCanvas->PaintText(pFont, Position, m_pSkin->GetColor(GTK_COLOR_TEXT), m_Text, GetDefaultFontSize());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TryDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKTreeViewItem::TryDragAndDrop(CDragAndDropSP& rDragAndDrop)
{
	rDragAndDrop.Reset(FNew FGTKDragAndDrop_TreeViewItem(m_This));
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKTreeViewItem::OnMouseClick(const FInputState& InputState, int Button)
{
	FGTKListViewItem::OnMouseClick(InputState, Button);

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
bool FGTKTreeViewItem::OnMouseDblClick(const FInputState& InputState, int Button)
{
	FGTKListViewItem::OnMouseDblClick(InputState, Button);

	m_bUnfolded = !m_bUnfolded;
	RebuildItemList();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeViewItem::RebuildItemList()
{
	FSharedPtr<FGTKTreeView> Owner = m_Owner.Lock();

	if (Owner)
		Owner->RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetIconOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGTKTreeViewItem::GetIconOffset() const
{
	return ivec2(m_Indentation + m_SkinPart_Expand.GetWidth() + 2, 0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextOffset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGTKTreeViewItem::GetTextOffset() const
{
	return ivec2(GetIconOffset().x + 18, 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKTreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKTreeView::FGTKTreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKTreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKTreeView::~FGTKTreeView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	// Create listview
	m_ListView.Reset(FNew FGTKListView);
	AddChild(m_ListView);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	m_ListView->OnProperties(Properties.GetContainer("ListView"));
	m_ListView->SetSize(m_Size);
	m_ListView->SetTileSize(ivec2(m_Size.x, 16));
	m_ListView->SetHorizontalTiling(false);

	m_ListView->m_Signal_OnSelect.AddListener(FNew FSignalFunction1<FGTKSelectEvent>(m_Signal_OnSelect));
	m_ListView->m_Signal_OnDeselect.AddListener(FNew FSignalFunction1<FGTKSelectEvent>(m_Signal_OnDeselect));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::Clear()
{
	m_AllItems.ClearAndDeallocate();
	m_RootItems.ClearAndDeallocate();
	m_ListView->Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::AddItem(const FGTKTreeViewItemSP& Item, FGTKTreeViewItemSP Parent)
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
void FGTKTreeView::RemoveItem(int Index)
{
	m_RootItems.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::RemoveItem(const FGTKTreeViewItemSP& Parent, int Index)
{
	Parent->m_Items.RemoveAt(Index);
	RebuildItemList();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::RebuildItemList()
{
	m_ListView->Clear();

	for (int i = 0; i < m_RootItems.GetSize(); i++)
		RebuildItemList(m_RootItems[i], 0);

	// Remove expired items
	for (int i = m_AllItems.GetSize(); i--;)
	{
		if (m_AllItems[i].IsExpired())
			m_AllItems.RemoveAt(i);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RebuildItemList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::RebuildItemList(const FGTKTreeViewItemSP& Item, int Indentation)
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
void FGTKTreeView::SetSize(const ivec2& Size)
{
	FGTKElement::SetSize(Size);
	m_ListView->SetSize(m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectedItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKTreeViewItemWP FGTKTreeView::GetSelectedItem()
{
	return m_ListView->GetSelectedItem();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKTreeView::Select(const FGTKTreeViewItemSP& Item)
{
	m_ListView->Select(Item);
}
