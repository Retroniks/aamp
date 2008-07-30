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
void NFramework::CGuiStringItem::Draw(CGuiRenderAdapter *pRenderAdapter, const CGuiSkin *pSkin, const ivec2 &Position)
{
	pRenderAdapter->DrawText(pSkin->GetFont(), Position.x, Position.y, m_String);
}

// ----------------------------------------------------------------
// Name:		GetSize
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiStringItem::GetSize(const CGuiSkin *pSkin)
{
	const CBitmapFont &Font = pSkin->GetFont();

	int w = Font.GetStringWidth(m_String) + Font.GetCharWidth();
	int h = Font.GetCharHeight();

	return ivec2(w, h);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiListBox::CGuiListBox()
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

	m_Scroll->SetSize(ivec2(15, m_Size.y - 2));
	m_Scroll->SetPosition(ivec2(1, 1));

	int BorderSize = 2;

	m_DisplayArea.x = 15 + BorderSize;
	m_DisplayArea.y = 2 + BorderSize;
	m_DisplayArea.z = m_Size.x - m_DisplayArea.x - BorderSize;
	m_DisplayArea.w = m_Size.y - m_DisplayArea.y - BorderSize;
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
	m_pRenderAdapter->SetClipBounds(ClipMin, ClipMax);

	int x = 0;
	int y = 0;

	for (int i = 0; i < m_Items.GetSize(); i++)
	{
		ivec2 ItemSize = m_Items[i]->GetSize(pSkin);

		if (x + ItemSize.x > m_DisplayArea.z && x > 0)
		{
			x = 0;
			y += ItemSize.y;

			if (y >= m_DisplayArea.w)
				break;
		}

		m_Items[i]->Draw(m_pRenderAdapter, pSkin, ivec2(m_DisplayArea.x + x, m_DisplayArea.y + y));

		x += ItemSize.x;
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

	if (m_Items.GetSize() > m_MaxVisibleItems)
		m_Scroll->SetMaxValue(m_Items.GetSize() - m_MaxVisibleItems);
	else
		m_Scroll->SetMaxValue(0);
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
void CGuiListBox::OnMouseDown(const ivec2 &MousePosition, int Button)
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
void CGuiListBox::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseLeave()
{
	m_ButtonStatus = 0;
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiListBox::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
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
