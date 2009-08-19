// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/string.h>
#include <framework/render/canvas.h>
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CListView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AcquireSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::AcquireSelection()
{
	CListViewItemSP Null;
	GetListView()->Select(Null);

	m_bSelectionAquired = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::ReleaseSelection()
{
	m_bSelectionAquired = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConfirmSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::ConfirmSelection()
{
	if (m_bSelectionAquired)
	{
		CListViewSP ListView = GetListView();
		ListView->Select(m_This.Lock());

		m_bSelectionAquired = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	// Handle drag and drop
	if (m_bTryDragAndDrop && !m_pSystem->IsDragAndDropping())
	{
		CDragAndDropSP DragAndDrop;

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
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	m_bTryDragAndDrop = Button == NInputKit::MB_LEFT;
	ConfirmSelection();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	m_bTryDragAndDrop = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::OnGotFocus()
{
	AcquireSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem::OnLostFocus()
{
	ReleaseSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListViewSP NFramework::NGui::CListViewItem::GetListView() const
{
	CElementSP Layer = m_Parent.Lock();
	F_ASSERT(Layer.IsValidPtr());
	CListViewSP ListView = Layer->GetParent().Lock();
	F_ASSERT(ListView.IsValidPtr());

	return ListView;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsSelected
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListViewItem::IsSelected() const
{
	return HasFocus() || GetListView()->GetSelectedItem().Lock().GetPtr() == this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectionColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CColor& CListViewItem::GetSelectionColor() const
{
	F_ASSERT(IsSelected());

	if (HasFocus())
		return m_pSkin->GetPaletteColor(COLOR_SELECTED);
	else
		return m_pSkin->GetPaletteColor(COLOR_SELECTED_OUT_OF_FOCUS);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListViewItem_String::Draw()
{
	const CFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	if (IsSelected())
	{
		CCanvasAttrib Attrib;
		Attrib.SetTexture(m_pSkin->GetBlackTexture());
		Attrib.SetAddColor(GetSelectionColor());
		
		m_pCanvas->DrawRect(Attrib, ivec2(0, 0), m_Size);
	}

	if (m_iIcon >= 0)
	{
		m_pSkin->Draw16x16Icon(m_pCanvas, ivec2(0, 0), m_iIcon);
		m_pCanvas->DrawText(Font, ivec2(20, 0), m_Text);
	}
	else
		m_pCanvas->DrawText(Font, ivec2(0, 0), m_Text);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListView::CListView()
{
	m_bHorizontalTiling = true;
	m_bButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CListView::~CListView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_SkinPart = CSkinPart(Coords, BorderSize);

	// Create sub-elements
	m_ItemLayer.Reset(new CElement);
	m_ScrollElement.Reset(new CVerticalScrollBar);

	AddElement(m_ItemLayer);
	AddElement(m_ScrollElement);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	m_ScrollElement->SetProperties(p.GetContainer("ScrollBar"));

	p.GetValue("bTiled", m_bHorizontalTiling);
	p.GetValue("TileSize", m_TileSize);

	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Draw()
{
	if (IsFlagSet(FLAG_SKIP_DRAW))
		return;

	m_ItemLayer->SetPosition(ivec2(0, -m_ScrollElement->GetValue()));

	m_pSkin->DrawTiled(m_pCanvas, m_SkinPart, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::DrawHierarchy(ivec2 AbsolutePosition)
{
	ivec2 Translation = AbsolutePosition + m_Position;

	m_pCanvas->SetTranslation(Translation);

	Draw();

	// Draw scrollbar
	m_ScrollElement->DrawHierarchy(Translation);

	// Draw items
	{
		ivec2 ClipMin(m_DisplayArea.x, m_DisplayArea.y);
		ivec2 ClipMax(m_DisplayArea.x + m_DisplayArea.z, m_DisplayArea.y + m_DisplayArea.w);

		m_pCanvas->SetTranslation(Translation);
		m_pCanvas->PushClipBounds(ClipMin, ClipMax);

		const ivec2 &ItemLayerPosition = m_ItemLayer->GetRelativePosition();
		Translation += ItemLayerPosition;

		// Find out first and last visible item to draw
		int FirstItem = m_nHorizontalItems * (-ItemLayerPosition.y / m_TileSize.y);
		int LastItem = FirstItem + m_nHorizontalItems * (1 + m_DisplayArea.w / m_TileSize.y);

		LastItem = Min(LastItem, m_Items.GetSize());

		for (int i = FirstItem; i < LastItem; i++)
			m_Items[i]->DrawHierarchy(Translation);

		m_pCanvas->PopClipBounds();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::Clear()
{
	if (m_SelectedItem.IsValidPtr())
	{
		m_SelectedItem.Reset();
		Signal_OnDeselect(CSelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
	}

	m_Items.Clear();

	if (m_ItemLayer.IsValidPtr())
		m_ItemLayer->RemoveAllElements();

	if (m_ScrollElement.IsValidPtr())
	{
		m_ScrollElement->SetValue(0);
		m_ScrollElement->SetMaxValue(0);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::AddItem(const CListViewItemSP &Item)
{
	bool bAtEnd = m_ScrollElement->GetValue() == m_ScrollElement->GetMaxValue();

	m_ItemLayer->AddElement(Item);
	m_Items.PushBack(Item);

	OnChanged();

	if (bAtEnd)
		m_ScrollElement->SetValue(m_ScrollElement->GetMaxValue());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::RemoveItem(const CListViewItemSP &Item)
{
	m_ItemLayer->RemoveElement(Item);
	m_Items.Remove(Item);

	if (Item == m_SelectedItem)
	{
		Signal_OnDeselect(CSelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
		m_SelectedItem.Reset();
	}

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::RemoveItem(int iItem)
{
	if (m_Items.IsValidIndex(iItem))
		RemoveItem(m_Items[iItem]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTileSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::SetTileSize(const ivec2 &TileSize)
{
	m_TileSize = TileSize;
	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_bButtonPressed = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	if (Button == NInputKit::MB_LEFT)
		m_bButtonPressed = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CListView::OnMouseWheel(const ivec2 &, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return m_ScrollElement->GetMaxValue() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::OnMouseLeave(const NInputKit::CMouseController &)
{
	m_bButtonPressed = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CListView::OnChanged()
{
	int nItems = m_Items.GetSize();

 	m_DisplayArea.x = 2+2;
 	m_DisplayArea.y = 2+2;
 	m_DisplayArea.z = Max(2+m_Size.x - m_DisplayArea.x*2 - m_ScrollElement->GetSize().x, 0);
 	m_DisplayArea.w = Max(2+m_Size.y - m_DisplayArea.y*2, 0);

	if (nItems > 0)
	{
		if (m_bHorizontalTiling)
		{
			m_nHorizontalItems = Max(m_DisplayArea.z / m_TileSize.x, 1);
			m_nHorizontalItems = Min(m_nHorizontalItems, nItems);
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
	int ScrollSize = Max(m_TileSize.y * m_nVerticalItems - m_DisplayArea.w, 0);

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
ivec2 CListView::GetItemPosition(int Index)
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
void CListView::Select(const CListViewItemSP &Item)
{
	CListViewItemSP PrevSelected = m_SelectedItem.Lock();
	m_SelectedItem = Item;

	if (Item.IsValidPtr())
		Signal_OnSelect(CSelectEvent(m_This.Lock(), Item));
	else
		Signal_OnDeselect(CSelectEvent(m_This.Lock(), PrevSelected));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TSharedPtr<CScrollBar> CListView::GetScrollBar()
{
	return m_ScrollElement;
}
