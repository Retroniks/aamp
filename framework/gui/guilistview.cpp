// ----------------------------------------------------------------
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiListView);

// ----------------------------------------------------------------
// Name:		AcquireSelection
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiListViewItem::AcquireSelection()
{
	m_Selected = true;
	return true;
}

// ----------------------------------------------------------------
// Name:		ReleaseSelection
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListViewItem::ReleaseSelection()
{
	m_Selected = false;
}

// ----------------------------------------------------------------
// Name:		ConfirmSelection
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListViewItem::ConfirmSelection()
{
	if (m_Selected)
	{
		CGuiElement *pLayer = m_Parent.Lock().Get();
		Assert(pLayer != 0x0);
		CGuiListView *pListView = RttiCast<CGuiListView>(pLayer->GetParent().Lock().Get());
		Assert(pListView!= 0x0);

		pListView->OnSelect(m_WeakThis.Lock().StaticCast<CGuiListViewItem>());
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiListViewItem::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	// Handle drag and drop
	if (m_TryDragAndDrop && m_Selected && !m_pSystem->IsDragAndDropping())
	{
		CGuiDragAndDropSPtr DragAndDrop;

		if (TryDragAndDrop(DragAndDrop))
		{
			ivec2 Offset = Mouse.GetCursorPosition() - GetAbsolutePosition();
			m_pSystem->SetDragAndDrop(DragAndDrop, Offset);
		}

		m_TryDragAndDrop = false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiListViewItem::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	m_TryDragAndDrop = Button == NInputKit::MB_LEFT;
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiListViewItem::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_TryDragAndDrop = false;

	ConfirmSelection();

	return true;
}

// ----------------------------------------------------------------
// Name:		OnGotFocus
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListViewItem::OnGotFocus()
{
	AcquireSelection();
}

// ----------------------------------------------------------------
// Name:		OnLostFocus
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListViewItem::OnLostFocus()
{
	ReleaseSelection();
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListView::CGuiListView()
{
	m_Tiled = true;
	m_ButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListView::~CGuiListView()
{
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiListView::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CGuiSkin::CImage(Coords, BorderSize);

	// Create sub-elements
	m_ItemLayer.Reset(new CGuiElement);
	m_ScrollElement.Reset(new CGuiVerticalScrollBar);

	AddElement(m_ItemLayer.StaticCast<CGuiElement>());
	AddElement(m_ScrollElement.StaticCast<CGuiElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiListView::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	m_ScrollElement->SetProperties(p.GetContainer("ScrollBar"));

	p.GetValue("Tiled", m_Tiled);
	p.GetValue("TileSize", m_TileSize);

	Assert(m_TileSize.x >= 0 && m_TileSize.y > 0);

	OnChanged();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiListView::Draw()
{
	// TODO: Move to OnScroll
	m_ItemLayer->SetPosition(ivec2(0, -m_ScrollElement->GetValue()));

	m_Image.DrawTiled(m_pRenderAdapter, ivec2(0, 0), m_Size);
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGuiListView::DrawHierarchy(ivec2 AbsolutePosition)
{
	ivec2 Translation = AbsolutePosition + m_Position;

	m_pRenderAdapter->SetTranslation(Translation);

	Draw();

	// Draw scrollbar
	m_ScrollElement->DrawHierarchy(Translation);

	// Draw items
	{
		ivec2 ClipMin(m_DisplayArea.x, m_DisplayArea.y);
		ivec2 ClipMax(m_DisplayArea.x + m_DisplayArea.z, m_DisplayArea.y + m_DisplayArea.w);

		m_pRenderAdapter->SetTranslation(Translation);
		m_pRenderAdapter->SetClipBounds(ClipMin, ClipMax);

		const ivec2 &ItemLayerPosition = m_ItemLayer->GetRelativePosition();
		Translation += ItemLayerPosition;

		// Find out first and last visible item to draw
		int FirstItem = m_NumHorizontalItems * (-ItemLayerPosition.y / m_TileSize.y);
		int LastItem = FirstItem + m_NumHorizontalItems * (1 + m_DisplayArea.w / m_TileSize.y);

		LastItem = Min(LastItem, m_Items.GetSize());

		for (int i = FirstItem; i < LastItem; i++)
			m_Items[i]->DrawHierarchy(Translation);

		m_pRenderAdapter->ResetClipBounds();
	}
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CGuiListView::Clear()
{
	m_Items.Clear();
	m_ItemLayer->RemoveAllElements();
	m_ScrollElement->SetMaxValue(0);
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CGuiListView::AddItem(const CGuiListViewItemSPtr &Item)
{
	Item->SetSize(m_TileSize);

	m_ItemLayer->AddElement(Item.StaticCast<CGuiElement>());
	m_Items.InsertLast(Item);

	OnChanged();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CGuiListView::RemoveItem(int Index)
{
	if (m_Items.IsValidIndex(Index))
	{
		m_ItemLayer->RemoveElement(m_Items[Index].StaticCast<CGuiElement>());
		m_Items.EraseAt(Index);

		OnChanged();
	}
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListView::SetSize(const ivec2 &Size)
{
	CGuiElement::SetSize(Size);
	OnChanged();
}

// ----------------------------------------------------------------
// Name:		SetTileSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListView::SetTileSize(const ivec2 &TileSize)
{
	m_TileSize = TileSize;
	Assert(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CGuiListView::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_ButtonPressed = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CGuiListView::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_ButtonPressed = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseWheel
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiListView::OnMouseWheel(const ivec2 &, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiListView::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_ButtonPressed = false;
}

// ----------------------------------------------------------------
// Name:		OnChanged
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListView::OnChanged()
{
	int BorderSize = 2;
	int NumItems = m_Items.GetSize();

	m_DisplayArea.x = 2 + BorderSize;
	m_DisplayArea.y = 2 + BorderSize;
	m_DisplayArea.z = Max(m_Size.x - m_DisplayArea.x - BorderSize - m_ScrollElement->GetSize().x, 0);
	m_DisplayArea.w = Max(m_Size.y - m_DisplayArea.y - BorderSize, 0);

	if (NumItems > 0)
	{
		if (m_Tiled)
		{
			m_NumHorizontalItems = Max(m_DisplayArea.z / m_TileSize.x, 1);
			m_NumHorizontalItems = Min(m_NumHorizontalItems, NumItems);
		}
		else
			m_NumHorizontalItems = 1;

		m_NumVerticalItems = NumItems / m_NumHorizontalItems + (NumItems % m_NumHorizontalItems > 0);
	}
	else
	{
		m_NumHorizontalItems = 0;
		m_NumVerticalItems = 0;
	}

	// Update scrollbar
	int ScrollSize = Max(m_TileSize.y * m_NumVerticalItems - m_DisplayArea.w, 0);

	m_ScrollElement->SetSize(ivec2(m_ScrollElement->GetSize().x, m_Size.y - 2));
	m_ScrollElement->SetPosition(ivec2(m_Size.x - m_ScrollElement->GetSize().x - 1, 1));
	m_ScrollElement->SetMaxValue(ScrollSize);

	// Update slider
	m_ItemLayer->SetPosition(ivec2(m_DisplayArea.x, m_DisplayArea.y));
	m_ItemLayer->SetSize(ivec2(m_DisplayArea.z, m_TileSize.y * m_NumVerticalItems));

	// Update item positions
	if (m_Items.IsNotEmpty())
	{
		ivec2 ItemPos = GetItemPosition(0) - ivec2(m_DisplayArea.x, m_DisplayArea.y);
		int MostLeftX = ItemPos.x;

		for (int i = 0; i < m_Items.GetSize(); i++)
		{
			m_Items[i]->SetPosition(ivec2(m_DisplayArea.x + ItemPos.x, m_DisplayArea.y + ItemPos.y));

			if ((i + 1) % m_NumHorizontalItems)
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

// ----------------------------------------------------------------
// Name:		GetItemPosition
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiListView::GetItemPosition(int Index)
{
	int x = 0;
	int y = -m_ScrollElement->GetValue();

	if (m_Tiled && m_Items.GetSize() > m_NumHorizontalItems)
		x = m_DisplayArea.z % m_TileSize.x / 2;

	x += m_TileSize.x * (Index % m_NumHorizontalItems);
	y += m_TileSize.y * (Index / m_NumHorizontalItems);

	return ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y);
}

// ----------------------------------------------------------------
// Name:		GetItemAbsolutePosition
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiListView::GetItemAbsolutePosition(int Index)
{
	return GetAbsolutePosition() + GetItemPosition(Index);
}

// ----------------------------------------------------------------
// Name:		OnSelect
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListView::OnSelect(const CGuiListViewItemSPtr &Item)
{
	SelectSignal(CGuiSelectEvent(m_WeakThis.Lock(), Item));
}

// ----------------------------------------------------------------
// Name:		GetScrollBar
// Description: None
// ----------------------------------------------------------------
TSharedPtr<CGuiScrollBar> NFramework::CGuiListView::GetScrollBar()
{
	return m_ScrollElement.StaticCast<CGuiScrollBar>();
}
