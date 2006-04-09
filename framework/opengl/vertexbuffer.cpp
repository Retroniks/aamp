// ----------------------------------------------------------------
// File: vertexbuffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "vertexbuffer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CVertexBuffer::CVertexBuffer()
{
	m_Mode = -1;
	m_Primitive = -1;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CVertexBuffer::~CVertexBuffer()
{
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::Clear()
{
	m_IndexCount	= 0;
	m_VertexCount	= 0;
	m_pIndexBuffer	= 0;
	m_pVertexBuffer = 0;	
}

// ----------------------------------------------------------------
// Name:		Render
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::Render()
{
	Assert(m_Mode != -1 && m_Primitive != -1);

	glVertexPointer(m_VertexComponents, GL_FLOAT, 0, m_pVertexBuffer);

	// Enable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		switch (m_Attributes[i].m_Channel)
		{
			case EAttributeChannel_Normal:
				glNormalPointer(GL_FLOAT, 0, m_Attributes[i].m_pData);
				break;

			case EAttributeChannel_TexCoord:
				glClientActiveTextureARB(m_Attributes[i].m_Index);
				glTexCoordPointer(m_Attributes[i].m_Size, GL_FLOAT, 0, m_Attributes[i].m_pData);
				break;

			case EAttributeChannel_Color:
				glColorPointer(m_Attributes[i].m_Size, GL_FLOAT, 0, m_Attributes[i].m_pData);
				break;
		}

		glEnableClientState(m_Attributes[i].m_Channel);
	}

	// Draw
	if (m_Mode == EMode_Indexed)
		glDrawElements(m_Primitive, m_IndexCount, GL_UNSIGNED_SHORT, m_pIndexBuffer);
	else
		glDrawArrays(m_Primitive, 0, m_VertexCount);

	// Disable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		if (m_Attributes[i].m_Channel == EAttributeChannel_TexCoord)
			glClientActiveTextureARB(m_Attributes[i].m_Index);

		glDisableClientState(m_Attributes[i].m_Channel);
	}

	glClientActiveTextureARB(0);
}

// ----------------------------------------------------------------
// Name:		RenderNoAttributes
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::RenderNoAttributes()
{
	glVertexPointer(m_VertexComponents, GL_FLOAT, 0, m_pVertexBuffer);

	// Draw
	if (m_Mode == EMode_Indexed)
		glDrawElements(m_Primitive, m_IndexCount, GL_UNSIGNED_SHORT, m_pIndexBuffer);
	else
		glDrawArrays(m_Primitive, 0, m_VertexCount);
}

// ----------------------------------------------------------------
// Name:		SetMode
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetMode(uint8 Mode)
{
	m_Mode = Mode;
}

// ----------------------------------------------------------------
// Name:		SetPrimitive
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetPrimitive(uint8 Primitive)
{
	m_Primitive = Primitive;
}

// ----------------------------------------------------------------
// Name:		SetIndexBuffer
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetIndexBuffer(const uint16 *pData, int Count)
{
	m_IndexCount = Count;
	m_pIndexBuffer = pData;
}

// ----------------------------------------------------------------
// Name:		SetVertexBuffer
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetVertexBuffer(const fp32 *pData, int Components, int Count)
{
	m_VertexCount = Count;
	m_VertexComponents = Components;
	m_pVertexBuffer = pData;
}
