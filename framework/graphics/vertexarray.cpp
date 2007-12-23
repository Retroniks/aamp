// ----------------------------------------------------------------
// File: vertexarray.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include "vertexarray.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CVertexArray::CVertexArray()
{
	m_Mode = -1;
	m_Primitive = -1;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CVertexArray::~CVertexArray()
{
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CVertexArray::Clear()
{
	m_IndexCount	= 0;
	m_VertexCount	= 0;
	m_pIndexArray	= 0;
	m_pVertexArray	= 0;	
}

// ----------------------------------------------------------------
// Name:		Render
// Description: None
// ----------------------------------------------------------------
void CVertexArray::Render() const
{
	Assert(m_Mode != -1 && m_Primitive != -1);

	glVertexPointer(m_VertexComponents, GL_FLOAT, 0, m_pVertexArray);

	// Enable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		if (!m_Attributes[i]->IsEnabled())
			continue;

		switch (m_Attributes[i]->GetChannel())
		{
			case ATTRIBUTECHANNEL_NORMAL:
				glNormalPointer(GL_FLOAT, 0, m_Attributes[i]->m_pData);
				break;

			case ATTRIBUTECHANNEL_TEXCOORD:
				glClientActiveTextureARB(GL_TEXTURE0 + m_Attributes[i]->GetIndex());
				glTexCoordPointer(m_Attributes[i]->GetSize(), GL_FLOAT, 0, m_Attributes[i]->m_pData);
				break;

			case ATTRIBUTECHANNEL_COLOR:
				glColorPointer(m_Attributes[i]->GetSize(), GL_FLOAT, 0, m_Attributes[i]->m_pData);
				break;
		}

		glEnableClientState(m_Attributes[i]->GetChannel());
	}

	// Draw
	if (m_Mode == MODE_INDEXED)
		glDrawElements(m_Primitive, m_IndexCount, GL_UNSIGNED_SHORT, m_pIndexArray);
	else
		glDrawArrays(m_Primitive, 0, m_VertexCount);

	// Disable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		if (!m_Attributes[i]->IsEnabled())
			continue;

		if (m_Attributes[i]->GetChannel() == ATTRIBUTECHANNEL_TEXCOORD)
			glClientActiveTextureARB(GL_TEXTURE0 + m_Attributes[i]->GetIndex());

		glDisableClientState(m_Attributes[i]->GetChannel());
	}

	glClientActiveTextureARB(GL_TEXTURE0);
}

// ----------------------------------------------------------------
// Name:		RenderNoAttributes
// Description: None
// ----------------------------------------------------------------
void CVertexArray::RenderNoAttributes() const
{
	glVertexPointer(m_VertexComponents, GL_FLOAT, 0, m_pVertexArray);

	// Draw
	if (m_Mode == MODE_INDEXED)
		glDrawElements(m_Primitive, m_IndexCount, GL_UNSIGNED_SHORT, m_pIndexArray);
	else
		glDrawArrays(m_Primitive, 0, m_VertexCount);
}

// ----------------------------------------------------------------
// Name:		SetMode
// Description: None
// ----------------------------------------------------------------
void CVertexArray::SetMode(uint8 Mode)
{
	m_Mode = Mode;
}

// ----------------------------------------------------------------
// Name:		SetPrimitive
// Description: None
// ----------------------------------------------------------------
void CVertexArray::SetPrimitive(uint8 Primitive)
{
	m_Primitive = Primitive;
}

// ----------------------------------------------------------------
// Name:		SetIndexArray
// Description: None
// ----------------------------------------------------------------
void CVertexArray::SetIndexArray(const uint16 *pData, int Count)
{
	m_IndexCount = Count;
	m_pIndexArray = pData;
}

// ----------------------------------------------------------------
// Name:		SetVertexArray
// Description: None
// ----------------------------------------------------------------
void CVertexArray::SetVertexArray(const fp32 *pData, int Components, int Count)
{
	m_VertexCount = Count;
	m_VertexComponents = Components;
	m_pVertexArray = pData;
}
