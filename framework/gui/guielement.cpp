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
CGuiElement::CGuiElement()
{
	m_ID = -1;
	m_Hot = false;
	m_Visible = true;
	m_pGuiSystem = 0x0;
	m_pRenderAdapter = 0x0;
}

// ----------------------------------------------------------------
// Name:		~CGuiElement
// Description: None
// ----------------------------------------------------------------
CGuiElement::~CGuiElement()
{
}

// ----------------------------------------------------------------
// Name:		SetGuiSystem
// Description: None
// ----------------------------------------------------------------
void CGuiElement::SetGuiSystem(CGuiSystem *pGuiSystem)
{
	m_pGuiSystem = pGuiSystem;
	m_pRenderAdapter = pGuiSystem->m_pRenderAdapter;
}

// ----------------------------------------------------------------
// Name:		AddElement
// Description: None
// ----------------------------------------------------------------
void CGuiElement::AddElement(const CGuiElementSPtr &Element)
{
	if (m_pGuiSystem && Element)
	{
		Element->m_pGuiSystem = m_pGuiSystem;
		Element->m_pRenderAdapter = m_pRenderAdapter;
		Element->m_Parent = m_WeakThis;
		Element->m_WeakThis = Element;
		Element->Initialize(*m_pGuiSystem->GetSkin());
		m_ChildElements.InsertLast(Element);
	}
}

// ----------------------------------------------------------------
// Name:		GetFocusedElement
// Description: None
// ----------------------------------------------------------------
CGuiElementSPtr CGuiElement::GetFocusedElement(const ivec2 &MousePosition, ivec2 ScreenPosition)
{
	if (!IsPointInside(MousePosition - ScreenPosition))
		return CGuiElementSPtr();

	for (int i = 0; i < m_ChildElements.GetSize(); i++)
	{
		CGuiElementSPtr Element = m_ChildElements[i]->GetFocusedElement(MousePosition, ScreenPosition + m_Position);

		if (Element)
			return Element;
	}

	return m_WeakThis.Lock();
}

// ----------------------------------------------------------------
// Name:		PostEvent
// Description: None
// ----------------------------------------------------------------
void CGuiElement::PostEvent(int Event, int32 Param)
{
	if (m_pGuiSystem && m_pGuiSystem->m_pEventCallback)
		m_pGuiSystem->m_pEventCallback->OnEvent(m_ID, Event, Param);
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGuiElement::DrawHierarchy(const CGuiSkin &Skin, ivec2 ScreenPosition)
{
	if (!m_Visible)
		return;

	m_pRenderAdapter->SetTranslation(ScreenPosition.x, ScreenPosition.y);

	Draw(Skin);

	m_pRenderAdapter->ResetTranslation();

	for (int i = 0; i < m_ChildElements.GetSize(); i++)
		m_ChildElements[i]->DrawHierarchy(Skin, ScreenPosition + m_Position);
}

// ----------------------------------------------------------------
// Name:		DrawTextHierarchy
// Description: None
// ----------------------------------------------------------------
void CGuiElement::DrawTextHierarchy(const CGuiSkin &Skin, ivec2 ScreenPosition)
{
	if (!m_Visible)
		return;

	m_pRenderAdapter->SetTranslation(ScreenPosition.x, ScreenPosition.y);

	DrawText(Skin);

	m_pRenderAdapter->ResetTranslation();

	for (int i = 0; i < m_ChildElements.GetSize(); i++)
		m_ChildElements[i]->DrawTextHierarchy(Skin, ScreenPosition + m_Position);
}
