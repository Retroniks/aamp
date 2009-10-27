// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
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
	m_pCanvas = 0x0;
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
void CElement::SetProperties(const CRegistry &Reg)
{
	const char *ppFlagTbl[] = {
		"AlwaysOnTop", "AlwaysOnBottom",
		"AnchorTop", "AnchorLeft",
		"AnchorRight", "AnchorBottom",
		"Visible", "NoDraw",
		"Clip", 0x0
	};

	ivec2 Position, Size;

	Reg.GetValue("Id", m_Id);
	Reg.GetValue("Margin", m_Margin);
	Reg.GetValue("PercentualSize", m_PercentualSize);
	Reg.GetValue("PercentualPosition", m_PercentualPosition);
	Reg.ParseFlags("Flags", m_Flags, ppFlagTbl);

	if (Reg.GetValue("Position", Position))
		SetPosition(Position);
	if (Reg.GetValue("Size", Size))
		SetSize(Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetGuiSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pCanvas = pGuiSystem->m_pCanvas;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::AddElement(const CElementSP &Element, int iTab)
{
	if (m_pSystem && Element.IsValidPtr())
	{
		Element->m_pSkin = m_pSkin;
		Element->m_pSystem = m_pSystem;
		Element->m_pCanvas = m_pCanvas;
		Element->m_Parent = m_This;
		Element->m_This = Element;
		Element->Initialize();

		if (Element->IsFlagSet(FLAG_ALWAYS_ON_BOTTOM))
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
void CElement::RemoveElement(const CElementSP &Element)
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
	CElementSP Parent = m_Parent.Lock();
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	while (Parent.IsValidPtr() && CClass::RTC_IsClass<CElementContainer>(Parent))
		Parent = Parent->GetParent().Lock();

	if (Parent.IsValidPtr())
	{
		if (m_PercentualSize.x >= 0)
			m_Size.x = (Parent->GetInnerSize().x * m_PercentualSize.x + 50) / 100;
		if (m_PercentualSize.y >= 0)
			m_Size.y = (Parent->GetInnerSize().y * m_PercentualSize.y + 50) / 100;
		if (m_PercentualPosition.x >= 0)
			m_Position.x = (Parent->GetInnerSize().x * m_PercentualPosition.x + 50) / 100;
		if (m_PercentualPosition.y >= 0)
			m_Position.y = (Parent->GetInnerSize().y * m_PercentualPosition.y + 50) / 100;
	}

	CElementArray Elements = m_Elements;

	for (int i = 0; i < Elements.GetSize(); i++)
	{
		if (CClass::RTC_IsClass<CElementContainer>(Elements[i]))
		{
			Elements.Append(Elements[i]->m_Elements);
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
		if (pElement->IsFlagSet(CElement::FLAG_ANCHOR_LEFT))
		{
			ChildSize.x -= Delta.x;
			ChildPosition.x += Delta.x;
		}
		if (pElement->IsFlagSet(CElement::FLAG_ANCHOR_TOP))
		{
			ChildSize.y -= Delta.y;
			ChildPosition.y += Delta.y;
		}
		if (pElement->IsFlagSet(CElement::FLAG_ANCHOR_RIGHT))
			ChildSize.x += Delta.x;
		if (pElement->IsFlagSet(CElement::FLAG_ANCHOR_BOTTOM))
			ChildSize.y += Delta.y;

		// Handle percentual size
		if (PercentualSize.x >= 0)
			ChildSize.x = (GetInnerSize().x * PercentualSize.x + 50) / 100;
		if (PercentualSize.y >= 0)
			ChildSize.y = (GetInnerSize().y * PercentualSize.y + 50) / 100;
		if (PercentualPos.x >= 0)
			ChildPosition.x = (GetInnerSize().x * PercentualPos.x + 50) / 100;
		if (PercentualPos.y >= 0)
			ChildPosition.y = (GetInnerSize().y * PercentualPos.y + 50) / 100;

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
		CElementSP Parent = m_Parent.Lock();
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
	Signal_OnFocusChanged(CFocusEvent(m_This.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnLostFocus()
{
	Signal_OnFocusChanged(CFocusEvent(m_This.Lock(), false));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFocusedElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementSP CElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!IsFlagSet(FLAG_VISIBLE) || !IsPointInside(MousePosition - AbsolutePosition))
		return CElementSP();

	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = m_Elements.GetSize(); i--;)
	{
		CElementSP Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element.IsValidPtr())
			return Element;
	}

	return m_This.Lock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::Draw()
{
	if (m_pLook && !IsFlagSet(FLAG_SKIP_DRAW))
		m_pLook->Draw(m_pCanvas, m_pSkin, this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::DrawHierarchy(ivec2 AbsolutePosition)
{
	if (!IsFlagSet(FLAG_VISIBLE))
		return;

	int DrawBuffer = GetDrawBuffer();

	if (DrawBuffer != -1)
	{
		//ivec2 ChildPosition = m_Margin;

		//m_pCanvas->SetDrawBuffer(DrawBuffer);

		//Draw();

		//for (int i = 0; i < m_Elements.GetSize(); i++)
		//	m_Elements[i]->DrawHierarchy(ChildPosition);

		//m_pCanvas->SetMainDrawBuffer();
	}
	else
	{
		m_pCanvas->SetTranslation(AbsolutePosition + m_Position);

		//if (1)
		//{
		//	ivec4 Color(255, 255, 0, 255);
		//	m_pCanvas->DrawLine(0, 0, m_Size.x, 0, Color);
		//	m_pCanvas->DrawLine(0, m_Size.y, m_Size.x, m_Size.y, Color);
		//	m_pCanvas->DrawLine(0, 0, 0, m_Size.y, Color);
		//	m_pCanvas->DrawLine(m_Size.x, 0, m_Size.x, m_Size.y, Color);
		//}

		Draw();

		if (IsFlagSet(FLAG_CLIP))
		{
			ivec2 ClipMin = m_Margin;
			ivec2 ClipMax = m_Size - m_Margin;

			if (ClipMax.x > ClipMin.x && ClipMax.y > ClipMin.y)
				m_pCanvas->PushClipBounds(ClipMin, ClipMax);
		}

		ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

		for (int i = 0; i < m_Elements.GetSize(); i++)
			m_Elements[i]->DrawHierarchy(ChildPosition);

		if (IsFlagSet(FLAG_CLIP))
			m_pCanvas->PopClipBounds();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsHot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsHot() const
{
	return m_pSystem->GetHotElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::HasFocus() const
{
	return m_pSystem->GetFocusElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFlag
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetFlag(int32 Flag, bool bOn)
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
// Function:	OnFlagChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnFlagChanged(int32 Flag, bool bOn)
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
// Function:	OnHide
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnHide()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->IsFlagSet(FLAG_VISIBLE))
			m_Elements[i]->OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnShow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnShow()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->IsFlagSet(FLAG_VISIBLE))
			m_Elements[i]->OnShow();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsVisible
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsVisible() const
{
	if (IsFlagSet(FLAG_VISIBLE))
	{
		if (m_Parent.IsValidPtr())
			return m_Parent.Lock()->IsVisible();

		return true;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(CElementContainer);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElementContainer::IsPointInside(const ivec2 &p) const
{
	ivec2 p2 = p - (m_Position + m_Margin);

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->IsPointInside(p2))
			return true;

	return false;
}
