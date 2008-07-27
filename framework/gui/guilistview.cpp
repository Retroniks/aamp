// ----------------------------------------------------------------
// File: guilistview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include <framework/base/string.h>
#include "components.h"
#include "guiskin.h"

using namespace NFramework;

REGISTER_CLASS(CGuiListView);

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListView::CGuiListView()
{
	m_ButtonStatus = 0;
	m_SelectedItem = -1;
	m_MaxVisibleItems = 0;
	//m_MaxVisibleItems = (h - 8) / 13;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiListView::Initialize(const CGuiSkin *pSkin)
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
void CGuiListView::SetProperties(const CPropertyContainer &p)
{
	p.GetValue("Size", m_Size);
	p.GetValue("Position", m_Position);

	m_Scroll->SetSize(ivec2(15, m_Size.y - 2));
	m_Scroll->SetPosition(ivec2(1, 1));
}
	
// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiListView::Draw(const CGuiSkin *pSkin)
{
	m_Image.DrawTiled(m_pRenderAdapter, m_Position, m_Size);

	//int EdgeSize = m_pElement->GetHeight(0);

	//pSkin->DrawTiledElement(m_pElement, 0, m_Position, m_Size);

	//int w = m_Size.x - 2*EdgeSize;
	//int h = m_Size.y - 2*EdgeSize;

	//if (w > 0 && h > 0 && m_pElement->GetNumParams() >= 3)
	//{
	//	int x = m_Position.x + EdgeSize;
	//	int y = m_Position.y + EdgeSize;

	//	NGraphics::SetColor(m_pElement->GetParam(0), m_pElement->GetParam(1), m_pElement->GetParam(2));
	//	NGraphics::SetTextureRect(false);
	//	NGraphics::QuickDrawRect(x, y, x+w, y+h); 
	//	NGraphics::SetTextureRect(true);
	//}
}

// ----------------------------------------------------------------
// Name:		DrawText
// Description: None
// ----------------------------------------------------------------
void CGuiListView::DrawText(const CGuiSkin *pSkin)
{
	if (m_Items.IsEmpty())
		return;

	int x = m_Position.x + 4;
	int y = m_Position.y + 4;

//	NGraphics::EnableScissorTest(x, y, x + m_Size.x - 8, y + m_Size.y - 8);

	for (int i = m_Scroll->GetCurValue(); i < m_Items.GetSize(); i++)
	{
		if (i == m_SelectedItem)
		{
//			NGraphics::SetColor(127, 177, 216);
//			NGraphics::SetTextureRect(false);
//			NGraphics::QuickDrawRect(x, y, x + m_Size.x - 24, y + pSkin->GetFont().GetCharHeight() + 1);
//			NGraphics::SetTextureRect(true);

			//pSkin->GetFont().Print(x, y, m_Items[i].GetPointer());
		}
		else
			//pSkin->GetFont().Print(x, y, m_Items[i].GetPointer());

		y += 13;

		if (y >= m_Position.y + m_Size.y)
			break;
	}

//	NGraphics::DisableScissorTest();
}

// ----------------------------------------------------------------
// Name:		SetSelectedItem
// Description: None
// ----------------------------------------------------------------
void CGuiListView::SetSelectedItem(int SelectedItem)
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
void CGuiListView::Clear()
{
	m_Items.Clear();
	m_Scroll->SetMaxValue(0);
	m_SelectedItem = -1;
}

// ----------------------------------------------------------------
// Name:		AddItem
// Description: None
// ----------------------------------------------------------------
void CGuiListView::AddItem(const CString &Item)
{
	m_Items.InsertLast(Item);

	if (m_Items.GetSize() > m_MaxVisibleItems)
		m_Scroll->SetMaxValue(m_Items.GetSize() - m_MaxVisibleItems);
	else
		m_Scroll->SetMaxValue(0);
}

// ----------------------------------------------------------------
// Name:		RemoveItem
// Description: None
// ----------------------------------------------------------------
void CGuiListView::RemoveItem(int Index)
{
	if (m_Items.IsValidIndex(Index))
	{
		m_Items.Erase(Index);

		if (m_Items.IsEmpty())
		{
			m_Scroll->SetMaxValue(0);
			m_SelectedItem = -1;
		}
		else
		{
			if (m_Items.GetSize() > m_MaxVisibleItems)
				m_Scroll->SetMaxValue(m_Items.GetSize() - m_MaxVisibleItems);
			else
				m_Scroll->SetMaxValue(0);

			if (m_SelectedItem >= m_Items.GetSize())
			{
				m_SelectedItem = 0;
				//PostEvent(CGuiSystem::EVENT_CHANGE, m_SelectedItem);
			}
		}
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiListView::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_ButtonStatus = 1;

	int x = MousePosition.x - m_Position.x;
	int y = MousePosition.y - m_Position.y;

	if (x >= 2 && y >= 2 && x < m_Size.x - 24 && y < m_Size.y - 2)
	{
		int Item = (y - 2) / 13;

		if (Item < m_Items.GetSize())
		{
			m_SelectedItem = Min(Item + m_Scroll->GetCurValue(), m_Items.GetSize() - 1);
			//PostEvent(CGuiSystem::EVENT_MOUSE_CLICK, m_SelectedItem);
		}
	}
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiListView::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiListView::OnMouseLeave()
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiListView::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_ButtonStatus == 0)
		return;

	int x = MousePosition.x - m_Position.x;
	int y = MousePosition.y - m_Position.y;

	if (x >= 2 && y >= 2 && x < m_Size.x - 24 && y < m_Size.y - 2)
	{
		int Item = (y - 2) / 13;

		if (Item < m_Items.GetSize())
		{
			m_SelectedItem = Min(Item + m_Scroll->GetCurValue(), m_Items.GetSize() - 1);
			//PostEvent(CGuiSystem::EVENT_MOUSE_CLICK, m_SelectedItem);
		}
	}
}
