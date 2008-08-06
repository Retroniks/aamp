// ----------------------------------------------------------------
// File: guilistbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include "guiscrollbar.h"
#include "guilistbox.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiListBox);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListBox::CGuiListBox()
{
	m_ButtonPressed = false;
	m_SelectedItem = -1;
	m_TileSize = ivec2(32, 32);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::Initialize(const CGuiSkin *pSkin)
{
	const CPropertyContainer &Container = pSkin->GetElementContainer("TextBox");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CGuiSkin::CImage(Coords, BorderSize);

	// Create vertical scrollbar
	m_Scroll.Reset(new CGuiVerticalScrollBar);

	AddElement(m_Scroll.StaticCast<CGuiElement>());
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::SetProperties(const CPropertyContainer &p)
{
	CGuiElement::SetProperties(p);

	m_Scroll->SetProperties(p.GetContainer("ScrollBar"));

	p.GetValue("TileSize", m_TileSize);
	Assert(m_TileSize.x > 0 && m_TileSize.y > 0);

	OnChanged();
}
	
// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::Draw(const CGuiSkin *pSkin)
{
	ivec2 ClipMin(m_DisplayArea.x, m_DisplayArea.y);
	ivec2 ClipMax(m_DisplayArea.x + m_DisplayArea.z, m_DisplayArea.y + m_DisplayArea.w);

	m_Image.DrawTiled(m_pRenderAdapter, m_Position, m_Size);
	m_pRenderAdapter->SetClipBounds(m_Position + ClipMin, m_Position + ClipMax);

	int ItemStartX = m_DisplayArea.z % m_TileSize.x / 2;
	int x = ItemStartX;
	int y = -m_Scroll->GetCurValue();

	for (int i = 0; i < m_Items.GetSize(); i++)
	{
		if (x + m_TileSize.x > m_DisplayArea.z && x > 0)
		{
			x = ItemStartX;
			y += m_TileSize.y;

			if (y >= m_DisplayArea.w)
				break;
		}

		if (y + m_TileSize.y > 0)
			m_Items[i]->Draw(m_pRenderAdapter, pSkin, m_Position + ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y), m_TileSize, i == m_SelectedItem);

		x += m_TileSize.x;
	}

	m_pRenderAdapter->ResetClipBounds();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::Clear()
{
	m_Items.Clear();
	m_Scroll->SetMaxValue(0);
	m_SelectedItem = -1;
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::AddItem(const CGuiListItemSPtr &Item)
{
	m_Items.InsertLast(Item);
	OnChanged();
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::RemoveItem(int Index)
{
	if (m_Items.IsValidIndex(Index))
	{
		m_Items.Erase(Index);
		OnChanged();
	}
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListBox::SetSize(const ivec2 &Size)
{
	CGuiElement::SetSize(Size);
	OnChanged();
}

// ----------------------------------------------------------------
// Name:		SetTileSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListBox::SetTileSize(const ivec2 &TileSize)
{
	m_TileSize = TileSize;
	Assert(m_TileSize.x > 0 && m_TileSize.y > 0);
	OnChanged();
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_ButtonPressed = true;

	ivec2 ScreenPosition = GetScreenPosition();

	int x = MousePosition.x - ScreenPosition.x;
	int y = MousePosition.y - ScreenPosition.y;
	int ItemStartX = m_DisplayArea.x + m_DisplayArea.z % m_TileSize.x / 2;
	int ItemStartY = m_DisplayArea.y;

	if (x > ItemStartX && x <= ItemStartX + m_DisplayArea.z &&
		y > ItemStartY && y <= ItemStartY + m_DisplayArea.w)
	{
		int SelectionX = (x - ItemStartX) / m_TileSize.x;
		int SelectionY = (y - ItemStartY + m_Scroll->GetCurValue()) / m_TileSize.y;
		m_SelectedItem = SelectionY * m_ItemsPerRow + SelectionX;

		if (!m_Items.IsValidIndex(m_SelectedItem))
			m_SelectedItem = -1;
	}
	else
		m_SelectedItem = -1;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonPressed = false;

	if (m_pEventHandler && m_SelectedItem != -1)
		m_pEventHandler->OnSelect(m_Id, m_SelectedItem);
}

// ----------------------------------------------------------------
// Name:		OnMouseWheel
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListBox::OnMouseWheel(const ivec2 &, int Delta)
{
	m_Scroll->Scroll(-Delta);
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseLeave()
{
	m_ButtonPressed = false;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (!m_ButtonPressed)
		return;

	if (m_SelectedItem != -1)
	{
		CGuiDragAndDropSPtr DragAndDrop;;

		if (m_Items[m_SelectedItem]->TryDragAndDrop(DragAndDrop))
			m_pGuiSystem->SetDragAndDrop(DragAndDrop);
	}
}

// ----------------------------------------------------------------
// Name:		OnChanged
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListBox::OnChanged()
{
	int BorderSize = 2;
	int NumItems = m_Items.GetSize();

	m_DisplayArea.x = 2 + BorderSize;
	m_DisplayArea.y = 2 + BorderSize;
	m_DisplayArea.z = m_Size.x - m_DisplayArea.x - BorderSize - m_Scroll->GetSize().x;
	m_DisplayArea.w = m_Size.y - m_DisplayArea.y - BorderSize;
	Assert(m_DisplayArea.z > 0 && m_DisplayArea.w > 0);

	m_ItemsPerRow = Max(m_DisplayArea.z / m_TileSize.x, 1);

	// Update scrollbar
	int NumVerticalItems = NumItems / m_ItemsPerRow + (NumItems % m_ItemsPerRow > 0);
	int ScrollSize = Max(m_TileSize.y * NumVerticalItems - m_DisplayArea.w, 0);

	m_Scroll->SetMaxValue(ScrollSize);
	m_Scroll->SetSize(ivec2(m_Scroll->GetSize().x, m_Size.y - 2));
	m_Scroll->SetPosition(ivec2(m_Size.x - m_Scroll->GetSize().x - 1, 1));
}
