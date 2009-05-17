// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "guirenderadapter.h"
#include "guielementcontainer.h"
#include "guielement.h"
#include "guisystem.h"

using namespace NFramework;
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElement::CElement()
{
	m_Flags = FLAG_VISIBLE;
	m_pSkin = 0x0;
	m_pLook = 0x0;
	m_pSystem = 0x0;
	m_UserData = 0;
	m_pRenderAdapter = 0x0;
	m_PercentualSize = ivec2(-1, -1);
	m_PercentualPosition = ivec2(-1, -1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElement::~CElement()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetProperties(const CPropertyContainer &p)
{
	bool bAnchor;
	bool bVisible;
	bool bClipping;
	bool bSkipDraw;
	ivec2 Position, Size;

	p.GetValue("Id", m_Id);
	p.GetValue("Margin", m_Margin);
	p.GetValue("PercentualSize", m_PercentualSize);
	p.GetValue("PercentualPosition", m_PercentualPosition);

	if (p.GetValue("bVisible", bVisible))
		SetFlag(FLAG_VISIBLE, bVisible);
	if (p.GetValue("bClipping", bClipping))
		SetFlag(FLAG_CLIPPING, bClipping);
	if (p.GetValue("bSkipDraw", bSkipDraw))
		SetFlag(FLAG_SKIP_DRAW, bSkipDraw);

	if (p.GetValue("Position", Position))
		SetPosition(Position);
	if (p.GetValue("Size", Size))
		SetSize(Size);
	if (p.GetValue("bAnchorTop", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_TOP, true);
	if (p.GetValue("bAnchorLeft", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_LEFT, true);
	if (p.GetValue("bAnchorRight", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_RIGHT, true);
	if (p.GetValue("bAnchorBottom", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_BOTTOM, true);
	if (p.GetValue("bAnchorAll", bAnchor) && bAnchor)
	{
		SetFlag(FLAG_ANCHOR_TOP, true);
		SetFlag(FLAG_ANCHOR_LEFT, true);
		SetFlag(FLAG_ANCHOR_RIGHT, true);
		SetFlag(FLAG_ANCHOR_BOTTOM, true);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetGuiSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pRenderAdapter = pGuiSystem->m_pRenderAdapter;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::AddElement(const CElementSPtr &Element, int iTab)
{
	if (m_pSystem && Element.IsValidPtr())
	{
		Element->m_pSkin = m_pSkin;
		Element->m_pSystem = m_pSystem;
		Element->m_pRenderAdapter = m_pRenderAdapter;
		Element->m_Parent = m_WeakThis;
		Element->m_WeakThis = Element;
		Element->Initialize();

		if (Element->CheckFlag(FLAG_ALWAYS_ON_BOTTOM))
			m_Elements.InsertAt(0, Element);
		else
			m_Elements.PushBack(Element);

		// Update attached children
		SetSize(m_Size);

		if (Element->IsVisible())
			Element->OnShow();
		else
			Element->OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::RemoveElement(const CElementSPtr &Element)
{
	m_Elements.Remove(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAllElements
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::RemoveAllElements()
{
	m_Elements.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetAbsolutePosition() const
{
	if (m_Parent.IsValidPtr())
		return m_Parent.Lock()->GetAbsolutePosition() + m_Position + m_Margin;
	else
		return m_Position + m_Margin;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetAbsolutePosition(const ivec2 &RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRelativePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetRelativePosition(const ivec2 &AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetSize(const ivec2 &Size)
{
	CElementSPtr Parent = m_Parent.Lock();
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	while (Parent.IsValidPtr() && RTC_IsClass<CElementContainer>(Parent.GetPtr()))
		Parent = Parent->GetParent().Lock();

	if (Parent.IsValidPtr())
	{
		if (m_PercentualSize.x >= 0)
			m_Size.x = (Parent->GetSize().x * m_PercentualSize.x + 50) / 100;
		if (m_PercentualSize.y >= 0)
			m_Size.y = (Parent->GetSize().y * m_PercentualSize.y + 50) / 100;
		if (m_PercentualPosition.x >= 0)
			m_Position.x = (Parent->GetSize().x * m_PercentualPosition.x + 50) / 100;
		if (m_PercentualPosition.y >= 0)
			m_Position.y = (Parent->GetSize().y * m_PercentualPosition.y + 50) / 100;
	}

	CElementArray Elements = m_Elements;

	for (int i = 0; i < Elements.GetSize(); i++)
	{
		if (RTC_IsClass<CElementContainer>(Elements[i].GetPtr()))
		{
			Elements.Concat(Elements[i]->m_Elements);
			Elements.RemoveAt(i--);
		}
	}

	// Resize anchored children
	for (int i = Elements.GetSize(); i--;)
	{
		CElement *pElement = Elements[i].GetPtr();

		ivec2 ChildSize = pElement->GetSize();
		ivec2 ChildPosition = pElement->GetRelativePosition();
		ivec2 PercentualSize = pElement->m_PercentualSize;
		ivec2 PercentualPos = pElement->m_PercentualPosition;

		// Handle anchors
		if (pElement->CheckFlag(CElement::FLAG_ANCHOR_LEFT))
		{
			ChildSize.x -= Delta.x;
			ChildPosition.x += Delta.x;
		}
		if (pElement->CheckFlag(CElement::FLAG_ANCHOR_TOP))
		{
			ChildSize.y -= Delta.y;
			ChildPosition.y += Delta.y;
		}
		if (pElement->CheckFlag(CElement::FLAG_ANCHOR_RIGHT))
			ChildSize.x += Delta.x;
		if (pElement->CheckFlag(CElement::FLAG_ANCHOR_BOTTOM))
			ChildSize.y += Delta.y;

		// Handle percentual size
		if (PercentualSize.x >= 0)
			ChildSize.x = (m_Size.x * PercentualSize.x + 50) / 100;
		if (PercentualSize.y >= 0)
			ChildSize.y = (m_Size.y * PercentualSize.y + 50) / 100;
		if (PercentualPos.x >= 0)
			ChildPosition.x = (m_Size.x * PercentualPos.x + 50) / 100;
		if (PercentualPos.y >= 0)
			ChildPosition.y = (m_Size.y * PercentualPos.y + 50) / 100;

		pElement->SetPosition(ChildPosition);
		pElement->SetSize(ChildSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsTopElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsTopElement() const
{
	if (m_Parent.IsValidPtr())
	{
		CElementSPtr Parent = m_Parent.Lock();
		return Parent->m_Elements.GetLast().GetPtr() == this && Parent->IsTopElement();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnGotFocus()
{
	OnFocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnLostFocus()
{
	OnFocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), false));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFocusedElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementSPtr CElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!CheckFlag(FLAG_VISIBLE) || !IsPointInside(MousePosition - AbsolutePosition))
		return CElementSPtr();

	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = m_Elements.GetSize(); i--;)
	{
		CElementSPtr Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element.IsValidPtr())
			return Element;
	}

	return m_WeakThis.Lock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::Draw()
{
	if (m_pLook && CheckFlag(FLAG_VISIBLE) && !CheckFlag(FLAG_SKIP_DRAW))
		m_pLook->Draw(m_pRenderAdapter, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::DrawHierarchy(ivec2 AbsolutePosition)
{
	if (!CheckFlag(FLAG_VISIBLE))
		return;

	int DrawBuffer = GetDrawBuffer();

	if (DrawBuffer != -1)
	{
		//ivec2 ChildPosition = m_Margin;

		//m_pRenderAdapter->SetDrawBuffer(DrawBuffer);

		//Draw();

		//for (int i = 0; i < m_Elements.GetSize(); i++)
		//	m_Elements[i]->DrawHierarchy(ChildPosition);

		//m_pRenderAdapter->SetMainDrawBuffer();
	}
	else
	{
		m_pRenderAdapter->SetTranslation(AbsolutePosition + m_Position);

		//if (1)
		//{
		//	ivec4 Color(255, 255, 0, 255);
		//	m_pRenderAdapter->DrawLine(0, 0, m_Size.x, 0, Color);
		//	m_pRenderAdapter->DrawLine(0, m_Size.y, m_Size.x, m_Size.y, Color);
		//	m_pRenderAdapter->DrawLine(0, 0, 0, m_Size.y, Color);
		//	m_pRenderAdapter->DrawLine(m_Size.x, 0, m_Size.x, m_Size.y, Color);
		//}

		Draw();

		if (CheckFlag(FLAG_CLIPPING))
		{
			ivec2 ClipMin = m_Margin;
			ivec2 ClipMax = m_Size - m_Margin;

			if (ClipMax.x > ClipMin.x && ClipMax.y > ClipMin.y)
				m_pRenderAdapter->PushClipBounds(ClipMin, ClipMax);
		}

		ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

		for (int i = 0; i < m_Elements.GetSize(); i++)
			m_Elements[i]->DrawHierarchy(ChildPosition);

		if (CheckFlag(FLAG_CLIPPING))
			m_pRenderAdapter->PopClipBounds();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsHot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsHot() const
{
	return m_pSystem->GetHotElement() == m_WeakThis;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::HasFocus() const
{
	return m_pSystem->GetFocusElement() == m_WeakThis;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SetFlag
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetFlag(EFlag Flag, bool bOn)
{
	bool bSet = m_Flags & Flag;

	if (bOn && !bSet)
	{
		m_Flags |= Flag;
		OnFlagChanged(Flag, bOn);
	}
	else if (!bOn && bSet)
	{
		m_Flags &= ~Flag;
		OnFlagChanged(Flag, bOn);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		OnFlagChanged
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnFlagChanged(EFlag Flag, bool bOn)
{
	if (Flag == FLAG_VISIBLE)
	{
		if (IsVisible())
			OnShow();
		else
			OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		OnHide
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnHide()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->CheckFlag(FLAG_VISIBLE))
			m_Elements[i]->OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		OnShow
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnShow()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->CheckFlag(FLAG_VISIBLE))
			m_Elements[i]->OnShow();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		IsVisible
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsVisible() const
{
	if (CheckFlag(FLAG_VISIBLE))
	{
		if (m_Parent.IsValidPtr())
			return m_Parent.Lock()->IsVisible();

		return true;
	}

	return false;
}
