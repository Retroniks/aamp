// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "guirenderadapter.h"
#include "guielement.h"
#include "guisystem.h"

using namespace NFramework;
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CElement
// Description: None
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElement::~CElement()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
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
	{
		if (bVisible)
			SetFlag(FLAG_VISIBLE);
		else
			ClearFlag(FLAG_VISIBLE);
	}

	if (p.GetValue("bClipping", bClipping))
	{
		if (bClipping)
			SetFlag(FLAG_CLIPPING);
		else
			ClearFlag(FLAG_CLIPPING);
	}

	if (p.GetValue("bSkipDraw", bSkipDraw))
	{
		if (bSkipDraw)
			SetFlag(FLAG_SKIP_DRAW);
		else
			ClearFlag(FLAG_SKIP_DRAW);
	}

	if (p.GetValue("Position", Position))
		SetPosition(Position);
	if (p.GetValue("Size", Size))
		SetSize(Size);
	if (p.GetValue("bAnchorTop", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_TOP);
	if (p.GetValue("bAnchorLeft", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_LEFT);
	if (p.GetValue("bAnchorRight", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_RIGHT);
	if (p.GetValue("bAnchorBottom", bAnchor) && bAnchor)
		SetFlag(FLAG_ANCHOR_BOTTOM);
	if (p.GetValue("bAnchorAll", bAnchor) && bAnchor)
	{
		SetFlag(FLAG_ANCHOR_TOP);
		SetFlag(FLAG_ANCHOR_LEFT);
		SetFlag(FLAG_ANCHOR_RIGHT);
		SetFlag(FLAG_ANCHOR_BOTTOM);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetGuiSystem
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pRenderAdapter = pGuiSystem->m_pRenderAdapter;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::AddElement(const CElementSPtr &Element, int iTab)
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

		// Update attached children
		SetSize(m_Size);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveElement
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::RemoveElement(const CElementSPtr &Element)
{
	m_Elements.Remove(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAllElements
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::RemoveAllElements()
{
	m_Elements.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetAbsolutePosition() const
{
	if (m_Parent)
		return m_Parent.Lock()->GetAbsolutePosition() + m_Position + m_Margin;
	else
		return m_Position + m_Margin;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetAbsolutePosition(const ivec2 &RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRelativePosition
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CElement::GetRelativePosition(const ivec2 &AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::SetSize(const ivec2 &Size)
{
	CElementSPtr Parent = m_Parent.Lock();
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	// Handle percentual size
	if (Parent)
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

	// Resize anchored children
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

		m_Elements[i]->SetPosition(ChildPosition);
		m_Elements[i]->SetSize(ChildSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsTopElement
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CElement::IsTopElement() const
{
	if (m_Parent)
	{
		CElementSPtr Parent = m_Parent.Lock();
		return Parent->m_Elements.GetLast().Get() == this && Parent->IsTopElement();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnGotFocus()
{
	OnFocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CElement::OnLostFocus()
{
	OnFocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), false));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFocusedElement
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementSPtr CElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!CheckFlag(FLAG_VISIBLE) || !IsPointInside(MousePosition - AbsolutePosition))
		return CElementSPtr();

	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = m_Elements.GetSize(); i--;)
	{
		CElementSPtr Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element)
			return Element;
	}

	return m_WeakThis.Lock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CElement::Draw()
{
	if (m_pLook && CheckFlag(FLAG_VISIBLE) && !CheckFlag(FLAG_SKIP_DRAW))
		m_pLook->Draw(m_pRenderAdapter, ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawHierarchy
// Description: None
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

		Draw();

		if (CheckFlag(FLAG_CLIPPING))
		{
			ivec2 ClipMin = m_Margin;
			ivec2 ClipMax = m_Size - m_Margin;

			if (ClipMax.x > ClipMin.x && ClipMax.y > ClipMin.y)
				m_pRenderAdapter->SetClipBounds(ClipMin, ClipMax);
		}

		ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

		for (int i = 0; i < m_Elements.GetSize(); i++)
			m_Elements[i]->DrawHierarchy(ChildPosition);

		if (CheckFlag(FLAG_CLIPPING))
			m_pRenderAdapter->ResetClipBounds();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsHot
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NGui::CElement::IsHot() const
{
	return m_pSystem->GetHotElement() == m_WeakThis;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasFocus
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NGui::CElement::HasFocus() const
{
	return m_pSystem->GetFocusElement() == m_WeakThis;
}
