// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/adt/string.h>
#include <framework/render/canvas.h>
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guiskin.h"

F_CLASS_REGISTER(FGTKListView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AcquireSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListViewItem::AcquireSelection()
{
	FGTKListViewItemSP Null;
	GetListView()->Select(Null);

	m_bSelectionAquired = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListViewItem::ReleaseSelection()
{
	m_bSelectionAquired = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConfirmSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListViewItem::ConfirmSelection()
{
	if (m_bSelectionAquired)
	{
		FGTKListViewSP ListView = GetListView();
		ListView->Select(m_This.Lock());

		m_bSelectionAquired = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListViewItem::OnMouseMove(const FInputState& InputState)
{
	// Handle drag and drop
	if (m_bTryDragAndDrop && !m_pRoot->IsDragAndDropping())
	{
		CDragAndDropSP DragAndDrop;

		if (TryDragAndDrop(DragAndDrop))
		{
			ivec2 Offset = InputState.GetMousePosition() - GetAbsolutePosition();
			m_pRoot->SetDragAndDrop(DragAndDrop, Offset);
		}

		m_bTryDragAndDrop = false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListViewItem::OnMouseClick(const FInputState& InputState, int Button)
{
	m_bTryDragAndDrop = Button == F_INPUT_MOUSE_0;
	ConfirmSelection();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListViewItem::OnMouseRelease(const FInputState&, int Button)
{
	m_bTryDragAndDrop = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusGained
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListViewItem::OnFocusGained()
{
	AcquireSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusLost
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListViewItem::OnFocusLost()
{
	ReleaseSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKListViewSP FGTKListViewItem::GetListView() const
{
	FGTKElementSP Layer = m_Parent.Lock();
	F_ASSERT(Layer != 0x0);
	FGTKListViewSP ListView = Layer->GetParent().Lock();
	F_ASSERT(ListView != 0x0);

	return ListView;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsSelected
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListViewItem::IsSelected() const
{
	return HasFocus() || GetListView()->GetSelectedItem().Lock() == this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectionColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FColor128f& FGTKListViewItem::GetSelectionColor() const
{
	if (HasFocus())
		return m_pSkin->GetColor(GTK_COLOR_HIGHLIGHT);
	else
		return m_pSkin->GetColor(GTK_COLOR_HIGHLIGHT_INACTIVE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListViewItem_String::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

	if (IsSelected())
	{
		pCanvas->PaintRect(FCanvasRect(ivec2(0), m_Size), GetSelectionColor());
	}

	if (m_iIcon >= 0)
	{
		m_pSkin->PaintIcon16(pCanvas, ivec2(0, 0), m_iIcon);
		pCanvas->PaintText(pFont, ivec2(20, 0), F_COLOR_BLACK, m_Text, GetDefaultFontSize());
	}
	else
		pCanvas->PaintText(pFont, ivec2(0, 0), F_COLOR_BLACK, m_Text, GetDefaultFontSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKListView::FGTKListView()
{
	m_bHorizontalTiling = true;
	m_bButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGTKListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKListView::~FGTKListView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	const FPropertyTree<>& Properties = m_pSkin->GetElementProperties("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Properties.GetValue("Coords", Coords);
	Properties.GetValue("BorderSize", BorderSize);

	m_SkinPart = FGTKSkinPart(Coords, BorderSize);

	// Create sub-elements
	m_ItemLayer.Reset(FNew FGTKElement);
	m_ScrollElement.Reset(FNew FGTKScrollBarVertical);

	AddChild(m_ItemLayer);
	AddChild(m_ScrollElement);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	m_ScrollElement->OnProperties(Properties.GetContainer("ScrollBar"));

	Properties.GetValue("bTiled", m_bHorizontalTiling);
	Properties.GetValue("TileSize", m_TileSize);

	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnPaint(FCanvas* pCanvas)
{
	if (HasStyle(STYLE_NO_DRAW))
		return;

	m_ItemLayer->SetPosition(ivec2(0, -m_ScrollElement->GetValue()));

	m_pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaintHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition)
{
	ivec2 Translation = AbsolutePosition + m_Position;

	pCanvas->SetTranslation(Translation);

	OnPaint(pCanvas);

	// Paint scrollbar
	m_ScrollElement->OnPaintHierarchy(pCanvas, Translation);

	// Paint items
	{
		ivec2 ClipMin(m_DisplayArea.x, m_DisplayArea.y);
		ivec2 ClipMax(m_DisplayArea.x + m_DisplayArea.z, m_DisplayArea.y + m_DisplayArea.w);

		pCanvas->SetTranslation(Translation);
		pCanvas->PushClipRect(ClipMin, ClipMax);

		const ivec2& ItemLayerPosition = m_ItemLayer->GetRelativePosition();
		Translation += ItemLayerPosition;

		// Find out first and last visible item to draw
		int FirstItem = m_nHorizontalItems * (-ItemLayerPosition.y / m_TileSize.y);
		int LastItem = FirstItem + m_nHorizontalItems * (1 + m_DisplayArea.w / m_TileSize.y);

		LastItem = FMin(LastItem, m_Items.GetSize());

		for (int i = FirstItem; i < LastItem; i++)
			m_Items[i]->OnPaintHierarchy(pCanvas, Translation);

		pCanvas->PopClipRect();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::Clear()
{
	if (!m_SelectedItem.IsExpired())
	{
		m_SelectedItem.Reset();
		m_Signal_OnDeselect(FGTKSelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
	}

	m_Items.Clear();

	if (m_ItemLayer)
		m_ItemLayer->RemoveChildren();

	if (m_ScrollElement)
	{
		m_ScrollElement->SetValue(0);
		m_ScrollElement->SetMaxValue(0);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::AddItem(const FGTKListViewItemSP& Item)
{
	bool bAtEnd = m_ScrollElement->GetValue() == m_ScrollElement->GetMaxValue();

	m_ItemLayer->AddChild(Item);
	m_Items.PushBack(Item);

	OnChanged();

	if (bAtEnd)
		m_ScrollElement->SetValue(m_ScrollElement->GetMaxValue());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::RemoveItem(const FGTKListViewItemSP& Item)
{
	m_ItemLayer->RemoveChild(Item);
	m_Items.Remove(Item);

	if (Item == m_SelectedItem)
	{
		m_Signal_OnDeselect(FGTKSelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
		m_SelectedItem.Reset();
	}

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::RemoveItem(int iItem)
{
	if (m_Items.IsValidIndex(iItem))
		RemoveItem(m_Items[iItem]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::SetSize(const ivec2& Size)
{
	FGTKElement::SetSize(Size);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTileSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::SetTileSize(const ivec2& TileSize)
{
	m_TileSize = TileSize;
	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListView::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		m_bButtonPressed = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListView::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		m_bButtonPressed = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKListView::OnMouseWheel(const FInputState&, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return m_ScrollElement->GetMaxValue() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnMouseLeave(const FInputState&)
{
	m_bButtonPressed = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::OnChanged()
{
	int nItems = m_Items.GetSize();

	m_DisplayArea.x = 2+2;
	m_DisplayArea.y = 2+2;
	m_DisplayArea.z = FMax(2+m_Size.x - m_DisplayArea.x*2 - m_ScrollElement->GetSize().x, 0);
	m_DisplayArea.w = FMax(2+m_Size.y - m_DisplayArea.y*2, 0);

	if (nItems > 0)
	{
		if (m_bHorizontalTiling)
		{
			m_nHorizontalItems = FMax(m_DisplayArea.z / m_TileSize.x, 1);
			m_nHorizontalItems = FMin(m_nHorizontalItems, nItems);
		}
		else
			m_nHorizontalItems = 1;

		m_nVerticalItems = nItems / m_nHorizontalItems + (nItems % m_nHorizontalItems > 0);
	}
	else
	{
		m_nHorizontalItems = 0;
		m_nVerticalItems = 0;
	}

	// Update scrollbar
	int ScrollSize = FMax(m_TileSize.y * m_nVerticalItems - m_DisplayArea.w, 0);

	m_ScrollElement->SetSizeY(m_Size.y - 2);
	m_ScrollElement->SetPosition(ivec2(m_Size.x - m_ScrollElement->GetSize().x, 1));
	m_ScrollElement->SetMaxValue(ScrollSize);

	// Update slider
	m_ItemLayer->SetPosition(ivec2(m_DisplayArea.x, m_DisplayArea.y));
	m_ItemLayer->SetSize(ivec2(m_DisplayArea.z, m_TileSize.y * m_nVerticalItems));

	// Update item positions
	if (m_Items.IsNotEmpty())
	{
		ivec2 ItemPos = GetItemPosition(0) - ivec2(m_DisplayArea.x, m_DisplayArea.y);
		int MostLeftX = ItemPos.x;

		for (int i = 0; i < m_Items.GetSize(); i++)
		{
			m_Items[i]->SetPosition(ivec2(m_DisplayArea.x + ItemPos.x, m_DisplayArea.y + ItemPos.y));

			if (m_bHorizontalTiling)
				m_Items[i]->SetSize(m_TileSize);
			else
				m_Items[i]->SetSize(ivec2(m_DisplayArea.z, m_TileSize.y));

			if ((i + 1) % m_nHorizontalItems)
			{
				ItemPos.x += m_TileSize.x;
			}
			else
			{
				ItemPos.x = MostLeftX;
				ItemPos.y += m_TileSize.y;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetItemPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGTKListView::GetItemPosition(int Index)
{
	int x = 0;
	int y = 0;

	if (m_bHorizontalTiling && m_Items.GetSize() > m_nHorizontalItems)
		x = m_DisplayArea.z % m_TileSize.x / 2;

	x += m_TileSize.x * (Index % m_nHorizontalItems);
	y += m_TileSize.y * (Index / m_nHorizontalItems);

	return ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKListView::Select(const FGTKListViewItemSP& Item)
{
	FGTKListViewItemSP PrevSelected = m_SelectedItem.Lock();
	m_SelectedItem = Item;

	if (Item)
		m_Signal_OnSelect(FGTKSelectEvent(m_This.Lock(), Item));
	else
		m_Signal_OnDeselect(FGTKSelectEvent(m_This.Lock(), PrevSelected));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FGTKScrollBar> FGTKListView::GetScrollBar()
{
	return m_ScrollElement;
}
