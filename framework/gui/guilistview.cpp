// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/string.h>
#include "guirenderadapter.h"
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CListView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AcquireSelection
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::AcquireSelection()
{
	m_bSelected = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseSelection
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::ReleaseSelection()
{
	m_bSelected = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConfirmSelection
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::ConfirmSelection()
{
	if (m_bSelected)
	{
		CElement *pLayer = m_Parent.Lock().Get();
		FW_ASSERT(pLayer != 0x0);
		CListView *pListView = RTC_Cast<CListView>(pLayer->GetParent().Lock().Get());
		FW_ASSERT(pListView!= 0x0);

		pListView->OnSelect(m_WeakThis.Lock().StaticCast<CListViewItem>());
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	// Handle drag and drop
	if (m_bTryDragAndDrop && m_bSelected && !m_pSystem->IsDragAndDropping())
	{
		CDragAndDropSPtr DragAndDrop;

		if (TryDragAndDrop(DragAndDrop))
		{
			ivec2 Offset = Mouse.GetCursorPosition() - GetAbsolutePosition();
			m_pSystem->SetDragAndDrop(DragAndDrop, Offset);
		}

		m_bTryDragAndDrop = false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	m_bTryDragAndDrop = Button == NInputKit::MB_LEFT;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseUp
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	m_bTryDragAndDrop = false;

	ConfirmSelection();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::OnGotFocus()
{
	AcquireSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::OnLostFocus()
{
	ReleaseSelection();
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewStringItem::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	if (m_bSelected)
	{
		m_pRenderAdapter->SetTexture(m_pSkin->GetBlackTexture());
		m_pRenderAdapter->SetAdditiveColor(m_pSkin->GetSelectionColor());
		m_pRenderAdapter->DrawRect(0, 0, m_Size.x, m_Size.y, 0, 0, 0, 0);
		m_pRenderAdapter->SetAdditiveColor(ivec4(0));
		m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());
	}

	if (m_iIcon >= 0)
	{
		m_pSkin->Draw16x16Icon(m_pRenderAdapter, ivec2(0, 0), m_iIcon);
		m_pRenderAdapter->DrawText(Font, ivec2(20, 0), m_Text);
	}
	else
		m_pRenderAdapter->DrawText(Font, ivec2(0, 0), m_Text);
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListView::CListView()
{
	m_bHorizontalTiling = true;
	m_bButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListView::~CListView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CSkin::CImage(Coords, BorderSize);

	// Create sub-elements
	m_ItemLayer.Reset(new CElement);
	m_ScrollElement.Reset(new CVerticalScrollBar);

	AddElement(m_ItemLayer.StaticCast<CElement>());
	AddElement(m_ScrollElement.StaticCast<CElement>());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ScrollElement->SetProperties(p.GetContainer("ScrollBar"));

	p.GetValue("bTiled", m_bHorizontalTiling);
	p.GetValue("TileSize", m_TileSize);

	FW_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Draw()
{
	if (CheckFlag(FLAG_SKIP_DRAW))
		return;

	// TODO: Move to OnScroll
	m_ItemLayer->SetPosition(ivec2(0, -m_ScrollElement->GetValue()));

	m_Image.DrawTiled(m_pRenderAdapter, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawHierarchy
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::DrawHierarchy(ivec2 AbsolutePosition)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Clear()
{
	m_Items.Clear();
	m_ItemLayer->RemoveAllElements();
	m_ScrollElement->SetValue(0);
	m_ScrollElement->SetMaxValue(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::AddItem(const CListViewItemSPtr &Item)
{
	m_ItemLayer->AddElement(Item.StaticCast<CElement>());
	m_Items.PushBack(Item);

	if (m_bHorizontalTiling)
		Item->SetSize(m_TileSize);
	else
		Item->SetSize(ivec2(m_DisplayArea.z, m_TileSize.y));

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::RemoveItem(const CListViewItemSPtr &Item)
{
	m_ItemLayer->RemoveElement(Item.StaticCast<CElement>());
	m_Items.Remove(Item);

	if (Item == m_SelectedItem)
		m_SelectedItem.Reset();

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::RemoveItem(int Index)
{
	if (m_Items.IsValidIndex(Index))
	{
		m_ItemLayer->RemoveElement(m_Items[Index].StaticCast<CElement>());
		m_Items.RemoveAt(Index);

		OnChanged();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTileSize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetTileSize(const ivec2 &TileSize)
{
	m_TileSize = TileSize;
	FW_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_bButtonPressed = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseUp
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_bButtonPressed = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseWheel(const ivec2 &, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return m_ScrollElement->GetMaxValue() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_bButtonPressed = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChanged
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::OnChanged()
{
	int BorderSize = 2;
	int NumItems = m_Items.GetSize();

	m_DisplayArea.x = 2 + BorderSize;
	m_DisplayArea.y = 2 + BorderSize;
	m_DisplayArea.z = Max(m_Size.x - m_DisplayArea.x - BorderSize - m_ScrollElement->GetSize().x, 0);
	m_DisplayArea.w = Max(m_Size.y - m_DisplayArea.y - BorderSize, 0);

	if (NumItems > 0)
	{
		if (m_bHorizontalTiling)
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
	m_ScrollElement->SetPosition(ivec2(m_Size.x - m_ScrollElement->GetSize().x, 1));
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetItemPosition
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CListView::GetItemPosition(int Index)
{
	int x = 0;
	int y = 0;

	if (m_bHorizontalTiling && m_Items.GetSize() > m_NumHorizontalItems)
		x = m_DisplayArea.z % m_TileSize.x / 2;

	x += m_TileSize.x * (Index % m_NumHorizontalItems);
	y += m_TileSize.y * (Index / m_NumHorizontalItems);

	return ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSelect
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::OnSelect(const CListViewItemSPtr &Item)
{
	m_SelectedItem = Item;
	OnSelectSignal(CSelectEvent(m_WeakThis.Lock(), Item));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScrollBar
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TSharedPtr<CScrollBar> CListView::GetScrollBar()
{
	return m_ScrollElement.StaticCast<CScrollBar>();
}
