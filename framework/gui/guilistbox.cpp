// ----------------------------------------------------------------
// File: guilistbox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include "components.h"
#include "guiscrollbar.h"
#include "guilistbox.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiListBox);

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiStringItem::Draw(CGuiRenderAdapter *pRenderAdapter, const CGuiSkin *pSkin, const ivec2 &Position, const ivec2 &Size, bool Selected)
{
	pRenderAdapter->DrawText(pSkin->GetFont(), Position.x, Position.y, m_String);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListBox::CGuiListBox()
{
	m_ButtonPressed = false;
	m_SelectedItem = -1;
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
	vec3 BackColor;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);
	Container.GetValue("BackColor", BackColor);

	m_Image = CGuiSkin::CImage(Coords, BorderSize);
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

	p.GetValue("TileSize", m_TileSize);
	m_Scroll->SetPosition(ivec2(1, 1));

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
// Name:		SetSelectedItem
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::SetSelectedItem(int SelectedItem)
{
	if (!m_Items.IsEmpty())
	{
		if (m_Items.IsValidIndex(SelectedItem))
			m_SelectedItem = SelectedItem;
		else
			m_SelectedItem = 0;			
	}
	else
		m_SelectedItem = -1;

//	PostEvent(CGuiSystem::EVENT_CHANGE, m_SelectedItem);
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
		m_SelectedItem = SelectionY * 3 + SelectionX;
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
}

// ----------------------------------------------------------------
// Name:		OnChanged
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiListBox::OnChanged()
{
	int BorderSize = 2;

	m_DisplayArea.x = 15 + BorderSize;
	m_DisplayArea.y = 2 + BorderSize;
	m_DisplayArea.z = m_Size.x - m_DisplayArea.x - BorderSize;
	m_DisplayArea.w = m_Size.y - m_DisplayArea.y - BorderSize;

	Assert(m_DisplayArea.z > 0 && m_DisplayArea.w > 0);

	// Update scrollbar
	int NumVerticalItems = 1 + m_Items.GetSize() * m_TileSize.x / m_DisplayArea.z;
	int ScrollSize = Max(m_TileSize.y * NumVerticalItems - m_DisplayArea.w, 0);

	m_Scroll->SetMaxValue(ScrollSize);
	m_Scroll->SetSize(ivec2(15, m_Size.y - 2));
}
