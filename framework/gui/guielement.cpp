// ----------------------------------------------------------------
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "guirenderadapter.h"
#include "guielement.h"
#include "guisystem.h"

using namespace NFramework;
using namespace NGui;

// ----------------------------------------------------------------
// Name:		CElement
// Description: None
// ----------------------------------------------------------------
CElement::CElement()
{
	m_Flags = 0;
	m_Anchor = 0;
	m_Visible = true;
	m_pSkin = 0x0;
	m_pSystem = 0x0;
	m_pRenderAdapter = 0x0;
}

// ----------------------------------------------------------------
// Name:		~CElement
// Description: None
// ----------------------------------------------------------------
CElement::~CElement()
{
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void CElement::SetProperties(const CPropertyContainer &p)
{
	bool Anchor;
	ivec2 Position, Size;

	p.GetValue("Id", m_Id);

	if (p.GetValue("AnchorTop", Anchor))
		SetFlag(FLAG_ANCHOR_TOP);
	if (p.GetValue("AnchorLeft", Anchor))
		SetFlag(FLAG_ANCHOR_LEFT);
	if (p.GetValue("AnchorRight", Anchor))
		SetFlag(FLAG_ANCHOR_RIGHT);
	if (p.GetValue("AnchorBottom", Anchor))
		SetFlag(FLAG_ANCHOR_BOTTOM);
	if (p.GetValue("Size", Size))
		SetSize(Size);
	if (p.GetValue("Position", Position))
		SetPosition(Position);
}

// ----------------------------------------------------------------
// Name:		SetGuiSystem
// Description: None
// ----------------------------------------------------------------
void CElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pRenderAdapter = pGuiSystem->m_pRenderAdapter;
}

// ----------------------------------------------------------------
// Name:		AddElement
// Description: None
// ----------------------------------------------------------------
void CElement::AddElement(const CElementSPtr &Element)
{
	if (m_pSystem && Element)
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
	}
}

// ----------------------------------------------------------------
// Name:		RemoveElement
// Description: None
// ----------------------------------------------------------------
void CElement::RemoveElement(const CElementSPtr &Element)
{
	m_Elements.Remove(Element);
}

// ----------------------------------------------------------------
// Name:		RemoveAllElements
// Description: None
// ----------------------------------------------------------------
void CElement::RemoveAllElements()
{
	m_Elements.Clear();
}

// ----------------------------------------------------------------
// Name:		GetAbsolutePosition
// Description: None
// ----------------------------------------------------------------
ivec2 CElement::GetAbsolutePosition() const
{
	if (m_Parent)
		return m_Parent.Lock()->GetAbsolutePosition() + m_Position + m_Margin;
	else
		return m_Position + m_Margin;
}

// ----------------------------------------------------------------
// Name:		GetAbsolutePosition
// Description: None
// ----------------------------------------------------------------
ivec2 CElement::GetAbsolutePosition(const ivec2 &RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ----------------------------------------------------------------
// Name:		GetRelativePosition
// Description: None
// ----------------------------------------------------------------
ivec2 CElement::GetRelativePosition(const ivec2 &AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void CElement::SetSize(const ivec2 &Size)
{
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	for (int i = 0; i < m_Elements.GetSize(); i++)
	{
		ivec2 ChildSize = m_Elements[i]->GetSize();
		ivec2 ChildPosition = m_Elements[i]->GetRelativePosition();

		if (m_Elements[i]->CheckFlag(CElement::FLAG_ANCHOR_LEFT))
		{
			ChildSize.x -= Delta.x;
			ChildPosition.x += Delta.x;
		}
		if (m_Elements[i]->CheckFlag(CElement::FLAG_ANCHOR_TOP))
		{
			ChildSize.y -= Delta.y;
			ChildPosition.y += Delta.y;
		}
		if (m_Elements[i]->CheckFlag(CElement::FLAG_ANCHOR_RIGHT))
			ChildSize.x += Delta.x;
		if (m_Elements[i]->CheckFlag(CElement::FLAG_ANCHOR_BOTTOM))
			ChildSize.y += Delta.y;

		m_Elements[i]->SetSize(ChildSize);
		m_Elements[i]->SetPosition(ChildPosition);
	}
}

// ----------------------------------------------------------------
// Name:		IsTopElement
// Description: None
// ----------------------------------------------------------------
bool CElement::IsTopElement() const
{
	if (m_Parent)
	{
		CElementSPtr Parent = m_Parent.Lock();
		return Parent->m_Elements.GetLast().Get() == this && Parent->IsTopElement();
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnGotFocus
// Description: None
// ----------------------------------------------------------------
void CElement::OnGotFocus()
{
	FocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), true));
}

// ----------------------------------------------------------------
// Name:		OnLostFocus
// Description: None
// ----------------------------------------------------------------
void CElement::OnLostFocus()
{
	FocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), false));
}

// ----------------------------------------------------------------
// Name:		GetFocusedElement
// Description: None
// ----------------------------------------------------------------
CElementSPtr CElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!IsVisible() || !IsPointInside(MousePosition - AbsolutePosition))
		return CElementSPtr();

	int LastIndex = m_Elements.GetSize() - 1;
	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = LastIndex; i >= 0; i--)
	{
		CElementSPtr Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element)
			return Element;
	}

	return m_WeakThis.Lock();
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CElement::DrawHierarchy(ivec2 AbsolutePosition)
{
	if (!m_Visible)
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

		Draw();

		ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

		for (int i = 0; i < m_Elements.GetSize(); i++)
			m_Elements[i]->DrawHierarchy(ChildPosition);
	}
}

// ----------------------------------------------------------------
// Name:		IsHot
// Description: None
// ----------------------------------------------------------------
bool NFramework::NGui::CElement::IsHot() const
{
	return m_pSystem->GetHotElement() == m_WeakThis;
}

// ----------------------------------------------------------------
// Name:		HasFocus
// Description: None
// ----------------------------------------------------------------
bool NFramework::NGui::CElement::HasFocus() const
{
	return m_pSystem->GetFocusElement() == m_WeakThis;
}
