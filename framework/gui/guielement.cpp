// ----------------------------------------------------------------
// File: guielement.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "guirenderadapter.h"
#include "guielement.h"
#include "guisystem.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		CGuiElement
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiElement::CGuiElement()
{
	m_Hot = false;
	m_Flags = 0;
	m_Visible = true;
	m_pSkin = 0x0;
	m_pSystem = 0x0;
	m_pRenderAdapter = 0x0;
}

// ----------------------------------------------------------------
// Name:		~CGuiElement
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiElement::~CGuiElement()
{
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::SetProperties(const CPropertyContainer &p)
{
	bool AutoResize = false;
	ivec2 Position, Size;

	p.GetValue("Id", m_Id);
	p.GetValue("AutoResize", AutoResize);

	if (p.GetValue("Size", Size))
		SetSize(Size);

	if (p.GetValue("Position", Position))
		SetPosition(Position);

	if (AutoResize)
		SetFlag(FLAG_AUTO_RESIZE);
}

// ----------------------------------------------------------------
// Name:		SetGuiSystem
// Description: None
// ----------------------------------------------------------------
void CGuiElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pSkin = pGuiSystem->GetSkin();
	m_pSystem = pGuiSystem;
	m_pRenderAdapter = pGuiSystem->m_pRenderAdapter;
}

// ----------------------------------------------------------------
// Name:		AddElement
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::AddElement(const CGuiElementSPtr &Element)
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
			m_Elements.InsertFirst(Element);
		else
			m_Elements.InsertLast(Element);
	}
}

// ----------------------------------------------------------------
// Name:		RemoveElement
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::RemoveElement(const CGuiElementSPtr &Element)
{
	m_Elements.Erase(Element);
}

// ----------------------------------------------------------------
// Name:		RemoveAllElements
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::RemoveAllElements()
{
	m_Elements.Clear();
}

// ----------------------------------------------------------------
// Name:		FindElement
// Description: None
// ----------------------------------------------------------------
NFramework::CGuiElementSPtr NFramework::CGuiElement::FindElement(const CString &Id)
{
	for (int i = 0; i < m_Elements.GetSize(); i++)
	{
		if (m_Elements[i]->GetId() == Id)	
			return m_Elements[i];

		CGuiElementSPtr Element = m_Elements[i]->FindElement(Id);

		if (Element)
			return Element;
	}

	return CGuiElementSPtr();
}

// ----------------------------------------------------------------
// Name:		GetAbsolutePosition
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiElement::GetAbsolutePosition() const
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
ivec2 NFramework::CGuiElement::GetAbsolutePosition(const ivec2 &RelativePosition) const
{
	return GetAbsolutePosition() + RelativePosition;
}

// ----------------------------------------------------------------
// Name:		GetRelativePosition
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::CGuiElement::GetRelativePosition(const ivec2 &AbsolutePosition) const
{
	return AbsolutePosition - GetAbsolutePosition();
}

// ----------------------------------------------------------------
// Name:		SetSize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::SetSize(const ivec2 &Size)
{
	ivec2 Delta = Size - m_Size;

	m_Size = Size;

	for (int i = 0; i < m_Elements.GetSize(); i++)
	{
		if (m_Elements[i]->CheckFlag(CGuiElement::FLAG_AUTO_RESIZE))
			m_Elements[i]->SetSize(m_Elements[i]->GetSize() + Delta);
	}
}

// ----------------------------------------------------------------
// Name:		IsTopElement
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiElement::IsTopElement() const
{
	if (m_Parent)
	{
		CGuiElementSPtr Parent = m_Parent.Lock();
		return Parent->m_Elements.GetLast().Get() == this && Parent->IsTopElement();
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnGotFocus
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::OnGotFocus()
{
	FocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), true));
}

// ----------------------------------------------------------------
// Name:		OnLostFocus
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiElement::OnLostFocus()
{
	FocusChangedSignal(CFocusEvent(m_WeakThis.Lock(), false));
}

// ----------------------------------------------------------------
// Name:		GetFocusedElement
// Description: None
// ----------------------------------------------------------------
CGuiElementSPtr CGuiElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 AbsolutePosition)
{
	if (!IsPointInside(MousePosition - AbsolutePosition))
		return CGuiElementSPtr();

	int LastIndex = m_Elements.GetSize() - 1;
	ivec2 ChildPosition = AbsolutePosition + m_Position + m_Margin;

	for (int i = LastIndex; i >= 0; i--)
	{
		CGuiElementSPtr Element = m_Elements[i]->GetFocusedElement(MousePosition, ChildPosition);

		if (Element)
			return Element;
	}

	return m_WeakThis.Lock();
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGuiElement::DrawHierarchy(ivec2 AbsolutePosition)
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
