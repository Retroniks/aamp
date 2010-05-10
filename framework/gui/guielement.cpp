// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guielement.h"
#include "guisystem.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_Element
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Element::CGTK_Element()
{
	m_Styles = STYLE_VISIBLE;
	m_pSkin = 0x0;
	m_pLook = 0x0;
	m_pSystem = 0x0;
	m_UserData = 0;
	m_pCanvas = 0x0;
	m_PercentualSize = ivec2(-1, -1);
	m_PercentualPosition = ivec2(-1, -1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGTK_Element
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Element::~CGTK_Element()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::SetProperties(const FRegistry<> &Reg)
{
	const char *ppFlagTbl[] = {
		"alwaysontop", "alwaysonbottom",
		"anchortop", "anchorleft",
		"anchorright", "anchorbottom",
		"visible", "nodraw",
		"nodrawchildren", "clip", 0x0
	};

	ivec2 Position, Size;

	Reg.GetValue("Id", m_Id);
	Reg.GetValue("Margin", m_Margin);
	Reg.GetValue("PercentualSize", m_PercentualSize);
	Reg.GetValue("PercentualPosition", m_PercentualPosition);
	Reg.ParseFlags("Flags", m_Styles, ppFlagTbl);

	if (Reg.GetValue("Position", Position))
		SetPosition(Position);
	if (Reg.GetValue("Size", Size))
		SetSize(Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetGuiSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::SetGuiSystem(CGTK_System *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pCanvas = pGuiSystem->m_pCanvas;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::AddElement(const CGTK_ElementSP &Element, int iTab)
{
	if (m_pSystem && Element.IsValidPtr())
	{
		Element->m_pSkin = m_pSystem->GetSkin();
		Element->m_pSystem = m_pSystem;
		Element->m_pCanvas = m_pCanvas;
		Element->m_Parent = m_This;
		Element->m_This = Element;
		Element->Initialize();

		if (Element->HasStyle(STYLE_ALWAYS_ON_BOTTOM))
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
void CGTK_Element::RemoveElement(const CGTK_ElementSP &Element)
{
	m_Elements.Remove(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAllElements
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::RemoveAllElements()
{
	m_Elements.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CGTK_Element::GetAbsolutePosition() const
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
ivec2 CGTK_Element::GetAbsolutePosition(const ivec2 &RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRelativePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CGTK_Element::GetRelativePosition(const ivec2 &AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::SetSize(const ivec2 &Size)
{
	CGTK_ElementSP Parent = m_Parent.Lock();
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	while (Parent.IsValidPtr() && FClass::RTC_IsClass<CGTK_ElementContainer>(Parent))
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
		if (FClass::RTC_IsClass<CGTK_ElementContainer>(Elements[i]))
		{
			Elements.Append(Elements[i]->m_Elements);
			Elements.RemoveAt(i--);
		}
	}

	// Resize anchored children
	for (int i = Elements.GetSize(); i--;)
	{
		CGTK_Element *pElement = Elements[i].GetPtr();

		ivec2 ChildSize = pElement->GetSize();
		ivec2 ChildPosition = pElement->GetRelativePosition();
		ivec2 PercentualSize = pElement->m_PercentualSize;
		ivec2 PercentualPos = pElement->m_PercentualPosition;

		// Handle anchors
		if (pElement->HasStyle(CGTK_Element::STYLE_ANCHOR_LEFT))
		{
			ChildSize.x -= Delta.x;
			ChildPosition.x += Delta.x;
		}
		if (pElement->HasStyle(CGTK_Element::STYLE_ANCHOR_TOP))
		{
			ChildSize.y -= Delta.y;
			ChildPosition.y += Delta.y;
		}
		if (pElement->HasStyle(CGTK_Element::STYLE_ANCHOR_RIGHT))
			ChildSize.x += Delta.x;
		if (pElement->HasStyle(CGTK_Element::STYLE_ANCHOR_BOTTOM))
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
bool CGTK_Element::IsTopElement() const
{
	if (m_Parent.IsValidPtr())
	{
		CGTK_ElementSP Parent = m_Parent.Lock();
		return Parent->m_Elements.GetLast().GetPtr() == this && Parent->IsTopElement();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnGotFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnGotFocus()
{
	Signal_OnFocusChanged(CGTK_FocusEvent(m_This.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnLostFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnLostFocus()
{
	Signal_OnFocusChanged(CGTK_FocusEvent(m_This.Lock(), false));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFocusedElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementSP CGTK_Element::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!HasStyle(STYLE_VISIBLE) || !IsPointInside(MousePosition - AbsolutePosition))
		return CGTK_ElementSP();

	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = m_Elements.GetSize(); i--;)
	{
		CGTK_ElementSP Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element.IsValidPtr())
			return Element;
	}

	return m_This.Lock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnPaint()
{
	if (m_pLook && !HasStyle(STYLE_NO_DRAW))
		m_pLook->Draw(m_pCanvas, m_pSkin, this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPainHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnPainHierarchy(ivec2 AbsolutePosition)
{
	if (!HasStyle(STYLE_VISIBLE))
		return;

	int DrawBuffer = GetDrawBuffer();

	if (DrawBuffer != -1)
	{
		//ivec2 ChildPosition = m_Margin;

		//m_pCanvas->SetDrawBuffer(DrawBuffer);

		//OnPaint();

		//for (int i = 0; i < m_Elements.GetSize(); i++)
		//	m_Elements[i]->OnPainHierarchy(ChildPosition);

		//m_pCanvas->SetMainDrawBuffer();
	}
	else
	{
		m_pCanvas->SetTranslation(AbsolutePosition + m_Position);

		OnPaint();

		if (HasStyle(STYLE_CLIP))
		{
			ivec2 ClipMin = m_Margin;
			ivec2 ClipMax = m_Size - m_Margin;

			if (ClipMax.x > ClipMin.x && ClipMax.y > ClipMin.y)
				m_pCanvas->PushClipRect(ClipMin, ClipMax);
		}

		ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

		if (!HasStyle(STYLE_NO_DRAW_CHILDREN))
		{
			for (int i = 0; i < m_Elements.GetSize(); i++)
				m_Elements[i]->OnPainHierarchy(ChildPosition);
		}

		if (HasStyle(STYLE_CLIP))
			m_pCanvas->PopClipRect();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsHot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Element::IsHot() const
{
	return m_pSystem->GetHotElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Element::HasFocus() const
{
	return m_pSystem->GetFocusElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::AddStyle(int Style)
{
	if (!(m_Styles & Style))
	{
		m_Styles |= Style;
		OnStyleChanged(Style, true);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::RemoveStyle(int Style)
{
	if (m_Styles & Style)
	{
		m_Styles &= ~Style;
		OnStyleChanged(Style, false);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnStyleChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnStyleChanged(int Style, bool bOn)
{
	if (Style == STYLE_VISIBLE)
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
void CGTK_Element::OnHide()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->HasStyle(STYLE_VISIBLE))
			m_Elements[i]->OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnShow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Element::OnShow()
{
	for (int i = m_Elements.GetSize(); i--;)
	{
		if (m_Elements[i]->HasStyle(STYLE_VISIBLE))
			m_Elements[i]->OnShow();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsVisible
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Element::IsVisible() const
{
	if (HasStyle(STYLE_VISIBLE))
	{
		if (m_Parent.IsValidPtr())
			return m_Parent.Lock()->IsVisible();

		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDefaultFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFont* CGTK_Element::GetDefaultFont()
{
	if (m_Styles & STYLE_TEXT_BOLD)
		return m_pSkin->GetFont(GTK_FONT_DEFAULT_BOLD);
	else
		return m_pSkin->GetFont(GTK_FONT_DEFAULT);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDefaultFontSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CGTK_Element::GetDefaultFontSize() const
{
	return m_pSkin->GetFontSize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(CGTK_ElementContainer);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_ElementContainer::IsPointInside(const ivec2 &p) const
{
	ivec2 p2 = p - (m_Position + m_Margin);

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->IsPointInside(p2))
			return true;

	return false;
}
