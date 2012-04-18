// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_element.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "gui_element.h"
#include "gui_root.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElement::FGUIElement()
{
	m_Styles = STYLE_VISIBLE;
	m_pSkin = 0x0;
	m_pLook = 0x0;
	m_pRoot = 0x0;
	m_UserData = 0;
	m_PercentualSize = ivec2(-1, -1);
	m_PercentualPosition = ivec2(-1, -1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUIElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElement::~FGUIElement()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnCreate(FGUIRoot* pRoot)
{
	m_pRoot = pRoot;
	m_pSkin = pRoot->GetSkin();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnProperties(const FPropertyTreeHashKey& Properties)
{
	const char* ppFlagTbl[] = {
		"alwaysontop", "alwaysonbottom",
		"anchortop", "anchorleft",
		"anchorright", "anchorbottom",
		"visible", "nodraw",
		"nodrawchildren", "clip", 0x0
	};

	ivec2 Position, Size;
	FString Identifier;

	Properties.GetValue("Id", Identifier);
	Properties.GetValue("Margin", m_Padding);
	Properties.GetValue("PercentualSize", m_PercentualSize);
	Properties.GetValue("PercentualPosition", m_PercentualPosition);
	Properties.ParseFlags("Flags", m_Styles, ppFlagTbl);

	if (Properties.GetValue("Position", Position))
		SetPosition(Position);
	if (Properties.GetValue("Size", Size))
		SetSize(Size);

	m_Identifier = FHash32(Identifier);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::AddChild(const FGUIElementSP& Element, int iTab)
{
	F_ASSERT2(m_pRoot != 0x0, "Element not initialized properly");

	if (!Element->m_pRoot)
		m_pRoot->InitializeElement(Element);

	Element->m_Parent = m_This;

	if (Element->HasStyle(STYLE_ALWAYS_ON_BOTTOM))
		m_Children.InsertAt(0, Element);
	else
		m_Children.PushBack(Element);

	// Update attached children
	SetSize(m_Size);

	if (Element->IsVisible())
		Element->OnShow();
	else
		Element->OnHide();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::RemoveChild(const FGUIElementSP& Element)
{
	m_Children.Remove(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveChildren
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::RemoveChildren()
{
	m_Children.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGUIElement::GetAbsolutePosition() const
{
	FGUIElementSP Parent = m_Parent.Lock();

	if (Parent)
		return Parent->GetAbsolutePosition() + m_Position + m_Padding;
	else
		return m_Position + m_Padding;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAbsolutePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGUIElement::GetAbsolutePosition(const ivec2& RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRelativePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGUIElement::GetRelativePosition(const ivec2& AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRect FGUIElement::GetRect() const
{
	return FGUIRect::SizeConstruct(ivec2(0, 0), m_Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRectAbsolute
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRect FGUIElement::GetRectAbsolute() const
{
	return GetRect() + GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContentRect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRect FGUIElement::GetContentRect() const
{
	return FGUIRect::SizeConstruct(m_Padding, m_Size - 2*m_Padding);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContentRectAbsolute
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRect FGUIElement::GetContentRectAbsolute() const
{
	return GetContentRect() + GetAbsolutePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::SetSize(const ivec2& Size)
{
	//F_ASSERT(Size.x >= 0 && Size.y >= 0);

	FGUIElementSP Parent = m_Parent.Lock();
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	if (Size.x >= 0)
		m_PercentualSize.x = -1;
	if (Size.y >= 0)
		m_PercentualSize.y = -1;

	while (Parent && Parent->IsClass<FGUIElementContainer>())
		Parent = Parent->GetParent().Lock();

	if (Parent)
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

	LElementArray Elements = m_Children;

	for (int i = 0; i < Elements.GetLength(); i++)
	{
		if (Elements[i]->IsClass<FGUIElementContainer>())
		{
			Elements.Append(Elements[i]->m_Children);
			Elements.RemoveAt(i--);
		}
	}

	// Resize anchored children
	for (int i = Elements.GetLength(); i--;)
	{
		FGUIElement* pElement = Elements[i];

		ivec2 ChildSize = pElement->GetSize();
		ivec2 ChildPosition = pElement->GetRelativePosition();
		ivec2 PercentualSize = pElement->m_PercentualSize;
		ivec2 PercentualPos = pElement->m_PercentualPosition;

		// Handle anchors
		if (pElement->HasStyle(FGUIElement::STYLE_ANCHOR_LEFT))
		{
			ChildSize.x -= Delta.x;
			ChildPosition.x += Delta.x;
		}
		if (pElement->HasStyle(FGUIElement::STYLE_ANCHOR_TOP))
		{
			ChildSize.y -= Delta.y;
			ChildPosition.y += Delta.y;
		}
		if (pElement->HasStyle(FGUIElement::STYLE_ANCHOR_RIGHT))
			ChildSize.x += Delta.x;
		if (pElement->HasStyle(FGUIElement::STYLE_ANCHOR_BOTTOM))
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

		F_ASSERT(ChildPosition.x != 1280);

		pElement->SetPosition(ChildPosition);
		pElement->SetSize(ChildSize);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsTopElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIElement::IsTopElement() const
{
	FGUIElementSP Parent = m_Parent.Lock();
	if (Parent)
		return Parent->m_Children.GetLast() == this && Parent->IsTopElement();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusGained
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnFocusGained()
{
	m_Signal_OnFocusChanged(FGUIFocusEvent(m_This.Lock(), true));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFocusLost
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnFocusLost()
{
	m_Signal_OnFocusChanged(FGUIFocusEvent(m_This.Lock(), false));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetElementFromPosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementSP FGUIElement::GetElementFromPosition(const ivec2& MousePosition, ivec2 AbsolutePosition)
{
	if (!HasStyle(STYLE_VISIBLE) || !IsPointInside(MousePosition - AbsolutePosition))
		return FGUIElementSP();

	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Padding;

	for (int i = m_Children.GetLength(); i--;)
	{
		FGUIElementSP Element = m_Children[i]->GetElementFromPosition(MousePosition, ChildPosition);

		if (Element)
			return Element;
	}

	return m_This.Lock();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnPaint(FCanvas* pCanvas)
{
	if (m_pLook && !HasStyle(STYLE_NO_DRAW))
		m_pLook->OnPaint(pCanvas, m_pSkin, this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaintHierarchy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition)
{
	if (HasStyle(STYLE_VISIBLE))
	{
		ivec2 ChildPosition = AbsolutePosition + m_Position;

		pCanvas->PushViewport(GetRect() + ChildPosition);

		OnPaint(pCanvas);

		if (!HasStyle(STYLE_NO_DRAW_CHILDREN))
		{
			for (int i = 0; i < m_Children.GetLength(); i++)
				m_Children[i]->OnPaintHierarchy(pCanvas, ChildPosition + m_Padding);
		}

		pCanvas->PopViewport();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsHot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIElement::IsHot() const
{
	return m_pRoot->GetHotElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HasFocus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIElement::HasFocus() const
{
	return m_pRoot->GetFocusElement() == m_This;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::AddStyle(int Style)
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
void FGUIElement::RemoveStyle(int Style)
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
void FGUIElement::OnStyleChanged(int Style, bool bOn)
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
void FGUIElement::OnHide()
{
	for (int i = m_Children.GetLength(); i--;)
	{
		if (m_Children[i]->HasStyle(STYLE_VISIBLE))
			m_Children[i]->OnHide();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnShow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElement::OnShow()
{
	for (int i = m_Children.GetLength(); i--;)
	{
		if (m_Children[i]->HasStyle(STYLE_VISIBLE))
			m_Children[i]->OnShow();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsVisible
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIElement::IsVisible() const
{
	if (HasStyle(STYLE_VISIBLE))
	{
		FGUIElementSP Parent = m_Parent.Lock();
		if (Parent)
			return Parent->IsVisible();

		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDefaultFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFont* FGUIElement::GetDefaultFont()
{
	if (m_Styles & STYLE_TEXT_BOLD)
		return m_pSkin->GetFont(F_GUI_FONT_DEFAULT_BOLD);
	else
		return m_pSkin->GetFont(F_GUI_FONT_DEFAULT);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDefaultFontSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGUIElement::GetDefaultFontSize() const
{
	return m_pSkin->GetFontSize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FGUIElementContainer);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIElementContainer::IsPointInside(const ivec2& p) const
{
	ivec2 p2 = p - (GetRelativePosition() + GetPadding());

	for (int i = 0; i < m_Children.GetLength(); i++)
		if (m_Children[i]->IsPointInside(p2))
			return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIElementContainer::OnPaintHierarchy(FCanvas* pCanvas, ivec2 AbsolutePosition)
{
	for (int i = 0; i < m_Children.GetLength(); i++)
		m_Children[i]->OnPaintHierarchy(pCanvas, AbsolutePosition);
}
