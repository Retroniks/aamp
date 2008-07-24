// ----------------------------------------------------------------
// File: guiscrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef FIXME
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiScrollBar::CGuiScrollBar()
{
	m_CurValue = 0;
	m_MaxValue = 0;
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiHorizontalScrollBar::CGuiHorizontalScrollBar(int x, int y, int w)
{
	m_Position.x = x;
	m_Position.y = y;
	m_Size.x = w;
	m_Size.y = 15;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::Initialize(const CGuiSkin &Skin)
{
	m_pElement = Skin.GetElement("horizontalscrollbar");
}

// ----------------------------------------------------------------
// Name:		GetValueFromPoint
// Description: None
// ----------------------------------------------------------------
int CGuiHorizontalScrollBar::GetValueFromPoint(int p)
{
	if (!m_pElement)
		return -1;

	if (m_MaxValue == 0)
		return 0;

	const int SliderWidth = m_pElement->GetWidth(4);
	const int w = m_Size.x - 2*32 - SliderWidth;
	const int half = w / (m_MaxValue * 2);

	return Clamp(m_MaxValue * (p - 31 - SliderWidth/2 + half) / w, 0, m_MaxValue);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::Draw(const CGuiSkin &Skin)
{
	//if (m_CurValue > m_MaxValue)
	//	m_CurValue = m_MaxValue;

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 1 ? 1 : 0, m_Position);
	//Skin.DrawElement(m_pElement, m_ButtonStatus == 2 ? 3 : 2, m_Position.x + 16, m_Position.y);

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 3 ? 1 : 0, m_Position.x + m_Size.x - 31, m_Position.y);
	//Skin.DrawElement(m_pElement, m_ButtonStatus == 4 ? 3 : 2, m_Position.x + m_Size.x - 15, m_Position.y);

	//Skin.DrawTiledElementH(m_pElement, 6, m_Position.x + 31, m_Position.y, m_Size.x - 2*31);

	//int x = 31;
	//
	//if (m_MaxValue > 0)
	//{
	//	int w = m_Size.x - 2 * 31 - m_pElement->GetWidth(4);
	//	x += w * m_CurValue / m_MaxValue;
	//}

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 5 ? 5 : 4, m_Position.x + x, m_Position.y);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	int x = MousePosition.x - m_Position.x;

	if (x < 16)
	{
		m_ButtonStatus = 1;

		if (m_CurValue > 0)
			m_CurValue--;
	}
	else if (x < 31)
	{
		m_ButtonStatus = 2;

		if (m_CurValue < m_MaxValue)
			m_CurValue++;
	}
	else if (x < m_Size.x - 31)
	{
		m_ButtonStatus = 5;
		m_CurValue = GetValueFromPoint(MousePosition.x - m_Position.x);

		m_pGuiSystem->LockElement(m_WeakThis.Lock());
		m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, true);
	}
	else if (x < m_Size.x - 16)
	{
		m_ButtonStatus = 3;

		if (m_CurValue > 0)
			m_CurValue--;
	}
	else if (x < m_Size.x)
	{
		m_ButtonStatus = 4;

		if (m_CurValue < m_MaxValue)
			m_CurValue++;
	}

	PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseUp(const ivec2 &_MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_ButtonStatus = 0;
	
	m_pGuiSystem->UnlockElement();
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, false);
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_ButtonStatus != 5)
		return;

	m_CurValue = GetValueFromPoint(MousePosition.x - m_Position.x);
	PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiHorizontalScrollBar::OnMouseLeave()
{
	m_ButtonStatus = 0;
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_Y, false);
}




// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiVertcalScrollBar::CGuiVertcalScrollBar(int x, int y, int h)
{
	m_Position.x = x;
	m_Position.y = y;
	m_Size.x = 15;
	m_Size.y = h;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::Initialize(const CGuiSkin &Skin)
{
	m_pElement = Skin.GetElement("verticalscrollbar");
}

// ----------------------------------------------------------------
// Name:		GetValueFromPoint
// Description: None
// ----------------------------------------------------------------
int CGuiVertcalScrollBar::GetValueFromPoint(int p)
{
	if (!m_pElement)
		return -1;

	if (m_MaxValue == 0)
		return 0;

	const int SliderHeight = m_pElement->GetHeight(4);
	const int h = m_Size.y - 2*32 - SliderHeight;
	const int half = h / m_MaxValue / 2;

	return Clamp(m_MaxValue * (p - 31 - SliderHeight/2 + half) / h, 0, m_MaxValue);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::Draw(const CGuiSkin &Skin)
{
	//if (m_CurValue > m_MaxValue)
	//	m_CurValue = m_MaxValue;

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 1 ? 1 : 0, m_Position);
	//Skin.DrawElement(m_pElement, m_ButtonStatus == 2 ? 3 : 2, m_Position + ivec2(0, 16));

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 3 ? 1 : 0, m_Position + ivec2(0, m_Size.y - 31));
	//Skin.DrawElement(m_pElement, m_ButtonStatus == 4 ? 3 : 2, m_Position + ivec2(0, m_Size.y - 15));

	//Skin.DrawTiledElementV(m_pElement, 6, m_Position + ivec2(0, 31), m_Size.y - 2*31);

	//int y = 31;

	//if (m_MaxValue > 0)
	//{
	//	int h = m_Size.y - 2 * 31 - m_pElement->GetHeight(4);
	//	y += h * m_CurValue / m_MaxValue;
	//}

	//Skin.DrawElement(m_pElement, m_ButtonStatus == 5 ? 5 : 4, m_Position + ivec2(0, y));
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::OnMouseDown(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	int y = MousePosition.y - m_Position.y;

	if (y < 16)
	{
		m_ButtonStatus = 1;

		if (m_CurValue > 0)
			m_CurValue--;
	}
	else if (y < 31)
	{
		m_ButtonStatus = 2;

		if (m_CurValue < m_MaxValue)
			m_CurValue++;
	}
	else if (y < m_Size.y - 31)
	{
		m_ButtonStatus = 5;
		m_CurValue = GetValueFromPoint(MousePosition.y - m_Position.y);

		m_pGuiSystem->LockElement(m_WeakThis.Lock());
		m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, true);
	}
	else if (y < m_Size.y - 16)
	{
		m_ButtonStatus = 3;

		if (m_CurValue > 0)
			m_CurValue--;
	}
	else if (y < m_Size.y)
	{
		m_ButtonStatus = 4;

		if (m_CurValue < m_MaxValue)
			m_CurValue++;
	}

	PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);
}

// ----------------------------------------------------------------
// Name:		OnMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)
{
	if (m_ButtonStatus != 5)
		return;

	m_CurValue = GetValueFromPoint(MousePosition.y - m_Position.y);
	PostEvent(CGuiSystem::EVENT_CHANGE, m_CurValue);
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::OnMouseUp(const ivec2 &MousePosition, int Button)
{
	if (Button != 0)
		return;

	m_ButtonStatus = 0;

	m_pGuiSystem->UnlockElement();
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, false);
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::OnMouseEnter()
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CGuiVertcalScrollBar::OnMouseLeave()
{
	m_ButtonStatus = 0;
	m_pGuiSystem->SetFlag(CGuiSystem::FLAG_LOCK_MOUSE_X, false);
}

#endif