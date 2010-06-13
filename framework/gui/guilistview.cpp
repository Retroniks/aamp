// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/string.h>
#include <framework/render/canvas.h>
#include "guiscrollbar.h"
#include "guilistview.h"
#include "guiskin.h"

F_CLASS_REGISTER(CGTK_ListView);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AcquireSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListViewItem::AcquireSelection()
{
	CGTK_ListViewItemSP Null;
	GetListView()->Select(Null);

	m_bSelectionAquired = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListViewItem::ReleaseSelection()
{
	m_bSelectionAquired = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConfirmSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListViewItem::ConfirmSelection()
{
	if (m_bSelectionAquired)
	{
		CGTK_ListViewSP ListView = GetListView();
		ListView->Select(m_This.Lock());

		m_bSelectionAquired = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListViewItem::OnMouseMove(const CMouse &Mouse)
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
bool CGTK_ListViewItem::OnMouseClick(const CMouse &Mouse, int Button)
{
	m_bTryDragAndDrop = Button == MOUSEBUTTON_LEFT;
	ConfirmSelection();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListViewItem::OnMouseRelease(const CMouse &, int Button)
{
	m_bTryDragAndDrop = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListViewItem::OnGotFocus()
{
	AcquireSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListViewItem::OnLostFocus()
{
	ReleaseSelection();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ListViewSP CGTK_ListViewItem::GetListView() const
{
	CGTK_ElementSP Layer = m_Parent.Lock();
	F_ASSERT(Layer.IsValidPtr());
	CGTK_ListViewSP ListView = Layer->GetParent().Lock();
	F_ASSERT(ListView.IsValidPtr());

	return ListView;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsSelected
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListViewItem::IsSelected() const
{
	return HasFocus() || GetListView()->GetSelectedItem().Lock().GetPtr() == this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSelectionColor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FColor& CGTK_ListViewItem::GetSelectionColor() const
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
void CGTK_ListViewItem_String::OnPaint(FCanvas* pCanvas)
{
	FFont *pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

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
// Function:	CGTK_ListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ListView::CGTK_ListView()
{
	m_bHorizontalTiling = true;
	m_bButtonPressed = false;
	m_TileSize = ivec2(32, 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGTK_ListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ListView::~CGTK_ListView()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::Initialize()
{
	const FRegistry<> &Container = m_pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_SkinPart = CGTK_SkinPart(Coords, BorderSize);

	// Create sub-elements
	m_ItemLayer.Reset(FNew CGTK_Element);
	m_ScrollElement.Reset(FNew CGTK_VerticalScrollBar);

	AddElement(m_ItemLayer);
	AddElement(m_ScrollElement);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::SetProperties(const FRegistry<> &Reg)
{
	CGTK_Element::SetProperties(Reg);

	m_ScrollElement->SetProperties(Reg.GetContainer("ScrollBar"));

	Reg.GetValue("bTiled", m_bHorizontalTiling);
	Reg.GetValue("TileSize", m_TileSize);

	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::OnPaint(FCanvas* pCanvas)
{
	if (HasStyle(STYLE_NO_DRAW))
		return;

	m_ItemLayer->SetPosition(ivec2(0, -m_ScrollElement->GetValue()));

	m_pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPainHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::OnPainHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition)
{
	ivec2 Translation = AbsolutePosition + m_Position;

	pCanvas->SetTranslation(Translation);

	OnPaint(pCanvas);

	// Paint scrollbar
	m_ScrollElement->OnPainHierarchy(pCanvas, Translation);

	// Paint items
	{
		ivec2 ClipMin(m_DisplayArea.x, m_DisplayArea.y);
		ivec2 ClipMax(m_DisplayArea.x + m_DisplayArea.z, m_DisplayArea.y + m_DisplayArea.w);

		pCanvas->SetTranslation(Translation);
		pCanvas->PushClipRect(ClipMin, ClipMax);

		const ivec2 &ItemLayerPosition = m_ItemLayer->GetRelativePosition();
		Translation += ItemLayerPosition;

		// Find out first and last visible item to draw
		int FirstItem = m_nHorizontalItems * (-ItemLayerPosition.y / m_TileSize.y);
		int LastItem = FirstItem + m_nHorizontalItems * (1 + m_DisplayArea.w / m_TileSize.y);

		LastItem = FMin(LastItem, m_Items.GetSize());

		for (int i = FirstItem; i < LastItem; i++)
			m_Items[i]->OnPainHierarchy(pCanvas, Translation);

		pCanvas->PopClipRect();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::Clear()
{
	if (m_SelectedItem.IsValidPtr())
	{
		m_SelectedItem.Reset();
		Signal_OnDeselect(CGTK_SelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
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
void CGTK_ListView::AddItem(const CGTK_ListViewItemSP &Item)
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
void CGTK_ListView::RemoveItem(const CGTK_ListViewItemSP &Item)
{
	m_ItemLayer->RemoveElement(Item);
	m_Items.Remove(Item);

	if (Item == m_SelectedItem)
	{
		Signal_OnDeselect(CGTK_SelectEvent(m_This.Lock(), m_SelectedItem.Lock()));
		m_SelectedItem.Reset();
	}

	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::RemoveItem(int iItem)
{
	if (m_Items.IsValidIndex(iItem))
		RemoveItem(m_Items[iItem]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::SetSize(const ivec2 &Size)
{
	CGTK_Element::SetSize(Size);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetTileSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::SetTileSize(const ivec2 &TileSize)
{
	m_TileSize = TileSize;
	F_ASSERT(m_TileSize.x >= 0 && m_TileSize.y > 0);
	OnChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListView::OnMouseClick(const CMouse &Mouse, int Button)
{
	if (Button == MOUSEBUTTON_LEFT)
		m_bButtonPressed = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListView::OnMouseRelease(const CMouse &, int Button)
{
	if (Button == MOUSEBUTTON_LEFT)
		m_bButtonPressed = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ListView::OnMouseWheel(const ivec2 &, int Delta)
{
	m_ScrollElement->Scroll(-Delta);
	return m_ScrollElement->GetMaxValue() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::OnMouseLeave(const CMouse &)
{
	m_bButtonPressed = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ListView::OnChanged()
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
ivec2 CGTK_ListView::GetItemPosition(int Index)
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
void CGTK_ListView::Select(const CGTK_ListViewItemSP &Item)
{
	CGTK_ListViewItemSP PrevSelected = m_SelectedItem.Lock();
	m_SelectedItem = Item;

	if (Item.IsValidPtr())
		Signal_OnSelect(CGTK_SelectEvent(m_This.Lock(), Item));
	else
		Signal_OnDeselect(CGTK_SelectEvent(m_This.Lock(), PrevSelected));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<CGTK_ScrollBar> CGTK_ListView::GetScrollBar()
{
	return m_ScrollElement;
}
