// ----------------------------------------------------------------
// File: listview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/func/string.h>
#include <framework/opengl/opengl.h>
#include "skin.h"
#include "gui.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CListView::CListView(int x, int y, int w, int h)
{
	m_Position.x	= x;
	m_Position.y	= y;
	m_Size.x		= w;
	m_Size.y		= h;

	m_ButtonStatus	= 0;
	m_SelectedItem	= -1;
	m_pScroll		= 0x0;

	m_MaxVisibleItems = (h - 8) / 13;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CListView::Prepare()
{
	int x = m_Position.x;
	int y = m_Position.y;

	m_pScroll = m_pGUI->AddVScrollBar(0, 0, m_Size.y - 4);
	m_pComponent = m_pGUI->GetSkin()->GetComponent("textbox");

	if (m_pScroll->GetSkinComponent())
		m_pScroll->SetPosition(ivec2(x + m_Size.x - m_pScroll->GetSkinComponent()->GetWidth(6) - 2, y + 2));
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CListView::Draw(const CSkin &Skin)
{
	int EdgeSize = m_pComponent->GetHeight(0);

	Skin.DrawTiledComponentH(m_pComponent, 0, m_Position, m_Size.x);
	Skin.DrawTiledComponentH(m_pComponent, 1, m_Position.x, m_Position.y + m_Size.y - EdgeSize, m_Size.x);
	Skin.DrawTiledComponentV(m_pComponent, 2, m_Position, m_Size.y);
	Skin.DrawTiledComponentV(m_pComponent, 3, m_Position.x  + m_Size.x - EdgeSize, m_Position.y, m_Size.y);

	int w = m_Size.x - 2*EdgeSize;
	int h = m_Size.y - 2*EdgeSize;

	if (w > 0 && h > 0 && m_pComponent->GetNumParams() >= 3)
	{
		int x = m_Position.x + EdgeSize;
		int y = m_Position.y + EdgeSize;

		NOpenGL::SetColor(m_pComponent->GetParam(0), m_pComponent->GetParam(1), m_pComponent->GetParam(2));
		NOpenGL::SetTextureRect(false);
		NOpenGL::QuickDrawRect(x, y, x+w, y+h); 
		NOpenGL::SetTextureRect(true);
		NOpenGL::SetColor(255, 255, 255);
	}
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CListView::DrawText(const CSkin &Skin)
{
	if (m_Items.IsEmpty())
		return;

	int x = m_Position.x + 4;
	int y = m_Position.y + 4;

	NOpenGL::EnableScissorTest(x, y, x + m_Size.x - 8, y + m_Size.y - 8);

	NOpenGL::SetColor(0, 0, 0);

	for (int i = m_pScroll->GetCurValue(); i < m_Items.GetLength(); i++)
	{
		if (i == m_SelectedItem)
		{
			NOpenGL::SetColor(127, 177, 216);
			NOpenGL::SetTextureRect(false);
			NOpenGL::QuickDrawRect(x, y, x + m_Size.x - 24, y + Skin.GetFont().GetCharHeight() + 1);
			NOpenGL::SetTextureRect(true);

			NOpenGL::SetColor(0, 0, 0);
			Skin.GetFont().Print(x, y, m_Items[i].GetPointer());
		}
		else
			Skin.GetFont().Print(x, y, m_Items[i].GetPointer());

		y += 13;

		if (y >= m_Position.y + m_Size.y)
			break;
	}

	NOpenGL::DisableScissorTest();
}

// ----------------------------------------------------------------
// Name:		SetSelectedItem
// Description: None
// ----------------------------------------------------------------
void CListView::SetSelectedItem(int SelectedItem)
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

	PostEvent(CGUI::EEvent_Change, m_SelectedItem);
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CListView::Clear()
{
	m_Items.Clear();
	m_pScroll->SetMaxValue(0);
	m_SelectedItem = -1;
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CListView::AddItem(const CString &Item)
{
	m_Items.InsertLast(Item);

	if (m_Items.GetLength() > m_MaxVisibleItems)
		m_pScroll->SetMaxValue(m_Items.GetLength() - m_MaxVisibleItems);
	else
		m_pScroll->SetMaxValue(0);
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CListView::RemoveItem(int Index)
{
	if (m_Items.EraseByIndex(Index))
	{
		if (m_Items.IsEmpty())
		{
			m_pScroll->SetMaxValue(0);
			m_SelectedItem = -1;
		}
		else
		{
			if (m_Items.GetLength() > m_MaxVisibleItems)
				m_pScroll->SetMaxValue(m_Items.GetLength() - m_MaxVisibleItems);
			else
				m_pScroll->SetMaxValue(0);

			if (m_SelectedItem >= m_Items.GetLength())
			{
				m_SelectedItem = 0;
				PostEvent(CGUI::EEvent_Change, m_SelectedItem);
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CListView::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_ButtonStatus = 1;

	int x = MousePosition.x - m_Position.x;
	int y = MousePosition.y - m_Position.y;

	if (x >= 2 && y >= 2 && x < m_Size.x - 24 && y < m_Size.y - 2)
	{
		int Item = (y - 2) / 13;

		if (Item < m_Items.GetLength())
		{
			m_SelectedItem = Min(Item + m_pScroll->GetCurValue(), m_Items.GetLength() - 1);
			PostEvent(CGUI::EEvent_MouseClick, m_SelectedItem);
		}
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CListView::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CListView::OnMouseLeave()
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CListView::OnMouseMove(const ivec2 &MousePosition)
{
	if (m_ButtonStatus == 0)
		return;

	int x = MousePosition.x - m_Position.x;
	int y = MousePosition.y - m_Position.y;

	if (x >= 2 && y >= 2 && x < m_Size.x - 24 && y < m_Size.y - 2)
	{
		int Item = (y - 2) / 13;

		if (Item < m_Items.GetLength())
		{
			m_SelectedItem = Min(Item + m_pScroll->GetCurValue(), m_Items.GetLength() - 1);
			PostEvent(CGUI::EEvent_MouseClick, m_SelectedItem);
		}
	}
}
