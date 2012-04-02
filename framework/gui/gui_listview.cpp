// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_listview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/adt/string.h>
#include <framework/render/canvas.h>
#include "gui_scrollbar.h"
#include "gui_listview.h"
#include "gui_skin.h"

F_CLASS_REGISTER(FGUIListView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AcquireSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListViewItem::AcquireSelection()
{
	FGUIListViewItemSP Null;
	GetListView()->Select(Null);

	m_bSelectionAquired = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListViewItem::ReleaseSelection()
{
	m_bSelectionAquired = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConfirmSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListViewItem::ConfirmSelection()
{
	if (m_bSelectionAquired)
	{
		FGUIListViewSP ListView = GetListView();
		ListView->Select(m_This.Lock());

		m_bSelectionAquired = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListViewItem::OnMouseMove(const FInputState& InputState)
{
	// Handle drag and drop
	if (m_bTryDragAndDrop && !m_pRoot->IsDragAndDropping())
	{
		FDragAndDropSP DragAndDrop;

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
bool FGUIListViewItem::OnMouseClick(const FInputState& InputState, int Button)
{
	m_bTryDragAndDrop = Button == F_INPUT_MOUSE_0;
	ConfirmSelection();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListViewItem::OnMouseRelease(const FInputState&, int Button)
{
	m_bTryDragAndDrop = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusGained
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListViewItem::OnFocusGained()
{
	AcquireSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusLost
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListViewItem::OnFocusLost()
{
	ReleaseSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIListViewSP FGUIListViewItem::GetListView() const
{
	FGUIElementSP Layer = m_Parent.Lock();
	F_ASSERT(Layer != 0x0);
	FGUIListViewSP ListView = Layer->GetParent().Lock();
	F_ASSERT(ListView != 0x0);

	return ListView;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsSelected
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListViewItem::IsSelected() const
{
	return HasFocus() || GetListView()->GetSelectedItem().Lock() == this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectionColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FColor128f& FGUIListViewItem::GetSelectionColor() const
{
	if (HasFocus())
		return m_pSkin->GetColor(F_GUI_COLOR_HIGHLIGHT);
	else
		return m_pSkin->GetColor(F_GUI_COLOR_HIGHLIGHT_INACTIVE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListViewItem_String::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(F_GUI_FONT_DEFAULT);

	FCanvasRect Rect = GetRect();

	if (IsSelected())
		pCanvas->PaintRect(Rect, GetSelectionColor());

	if (m_iIcon >= 0)
	{
		Rect.AdjustLeft(20);
		m_pSkin->PaintIcon16(pCanvas, ivec2(0, 0), m_iIcon);
		pCanvas->PaintText(pFont, Rect, F_COLOR_BLACK, m_Text, GetDefaultFontSize(), F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER);
	}
	else
		pCanvas->PaintText(pFont, Rect, F_COLOR_BLACK, m_Text, GetDefaultFontSize(), F_CANVAS_TEXTSTYLE_ALIGN_V_CENTER);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIListView::FGUIListView()
{
	m_bHorizontalTiling = true;
	m_bButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUIListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIListView::~FGUIListView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	const FPropertyTreeHashKey& Properties = m_pSkin->GetElementProperties("TextBox");

	ivec2 Margin;
	ivec4 Coords;

	Properties.GetValue("Margin", Margin);
	Properties.GetValue("Coords", Coords);

	m_SkinPart = FGUISkinPart(Coords, Margin);

	// Create sub-elements
	m_ItemLayer.Reset(FNew FGUIElement);
	m_ScrollElement.Reset(FNew FGUIScrollBarVertical);

	AddChild(m_ItemLayer);
	AddChild(m_ScrollElement);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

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
void FGUIListView::OnPaint(FCanvas* pCanvas)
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
void FGUIListView::OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition)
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

		LastItem = FMin(LastItem, m_Items.GetLength());

		for (int i = FirstItem; i < LastItem; i++)
			m_Items[i]->OnPaintHierarchy(pCanvas, Translation);

		pCanvas->PopClipRect();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::Clear()
{
	if (m_SelectedItem.Lock())
	{
		m_SelectedItem.Reset();
		m_Signal_OnDeselect(FGUISelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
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
void FGUIListView::AddItem(const FGUIListViewItemSP& Item)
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
void FGUIListView::RemoveItem(const FGUIListViewItemSP& Item)
{
	m_ItemLayer->RemoveChild(Item);
	m_Items.Remove(Item);

	if (Item == m_SelectedItem)
	{
		m_Signal_OnDeselect(FGUISelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
		m_SelectedItem.Reset();
	}

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::RemoveItem(int iItem)
{
	if (m_Items.IsValidIndex(iItem))
		RemoveItem(m_Items[iItem]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::SetSize(const ivec2& Size)
{
	FGUIElement::SetSize(Size);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTileSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::SetTileSize(const ivec2& TileSize)
{
	m_TileSize = TileSize;
	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListView::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		m_bButtonPressed = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListView::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		m_bButtonPressed = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIListView::OnMouseWheel(const FInputState&, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return m_ScrollElement->GetMaxValue() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::OnMouseLeave(const FInputState&)
{
	m_bButtonPressed = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::OnChanged()
{
	int nItems = m_Items.GetLength();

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
	if (m_Items.IsNonEmpty())
	{
		ivec2 ItemPos = GetItemPosition(0) - ivec2(m_DisplayArea.x, m_DisplayArea.y);
		int MostLeftX = ItemPos.x;

		for (int i = 0; i < m_Items.GetLength(); i++)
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
ivec2 FGUIListView::GetItemPosition(int Index)
{
	int x = 0;
	int y = 0;

	if (m_bHorizontalTiling && m_Items.GetLength() > m_nHorizontalItems)
		x = m_DisplayArea.z % m_TileSize.x / 2;

	x += m_TileSize.x * (Index % m_nHorizontalItems);
	y += m_TileSize.y * (Index / m_nHorizontalItems);

	return ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIListView::Select(const FGUIListViewItemSP& Item)
{
	FGUIListViewItemSP PrevSelected = m_SelectedItem.Lock();
	m_SelectedItem = Item;

	if (Item)
		m_Signal_OnSelect(FGUISelectEvent(m_This.Lock(), Item));
	else
		m_Signal_OnDeselect(FGUISelectEvent(m_This.Lock(), PrevSelected));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FGUIScrollBar> FGUIListView::GetScrollBar()
{
	return m_ScrollElement;
}
