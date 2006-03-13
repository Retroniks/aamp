// ----------------------------------------------------------------
// File: vertexbuffer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/opengl/device.h>
#include "vertexbuffer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CVertexBuffer::CVertexBuffer()
{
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
	g_pGLDevice->VA_VertexPointer(m_VertexComponents, EFloat, m_pVertexBuffer);

	// Enable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		switch (m_Attributes[i].m_Channel)
		{
			case EAttributeChannel_Normal:
				g_pGLDevice->VA_NormalPointer(EFloat, m_Attributes[i].m_pData);
				break;

			case EAttributeChannel_TexCoord:
				g_pGLDevice->Texture_SetClientActiveUnit(m_Attributes[i].m_Index);
				g_pGLDevice->VA_TexCoordPointer(m_Attributes[i].m_Size, EFloat, m_Attributes[i].m_pData);
				break;

			case EAttributeChannel_Color:
				g_pGLDevice->VA_ColorPointer(m_Attributes[i].m_Size, EFloat, m_Attributes[i].m_pData);
				break;
		}

		g_pGLDevice->VA_EnableClientState(m_Attributes[i].m_Channel);
	}

	// Draw
	if (m_Mode == EMode_Indexed)
		g_pGLDevice->VA_DrawElements(m_Primitive, EUnsignedShort, m_IndexCount, m_pIndexBuffer);
	else
		g_pGLDevice->VA_DrawArray(m_Primitive, m_VertexCount);

	// Disable States
	for (int i = 0; i < m_Attributes.GetLength(); i++)
	{
		if (m_Attributes[i].m_Channel == EAttributeChannel_TexCoord)
			g_pGLDevice->Texture_SetClientActiveUnit(m_Attributes[i].m_Index);

		g_pGLDevice->VA_DisableClientState(m_Attributes[i].m_Channel);
	}

	g_pGLDevice->Texture_SetClientActiveUnit(0);
}

// ----------------------------------------------------------------
// Name:		RenderNoAttributes
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::RenderNoAttributes()
{
	g_pGLDevice->VA_EnableVertexArray();
	g_pGLDevice->VA_VertexPointer(m_VertexComponents, EFloat, m_pVertexBuffer);

	// Draw
	if (m_Mode == EMode_Indexed)
		g_pGLDevice->VA_DrawElements(m_Primitive, EUnsignedShort, m_IndexCount, m_pIndexBuffer);
	else
		g_pGLDevice->VA_DrawArray(m_Primitive, m_VertexCount);

	g_pGLDevice->Texture_SetClientActiveUnit(0);
}

// ----------------------------------------------------------------
// Name:		SetMode
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetMode(uint8 _Mode)
{
	m_Mode = _Mode;
}

// ----------------------------------------------------------------
// Name:		SetPrimitive
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetPrimitive(uint8 _Primitive)
{
	m_Primitive = _Primitive;
}

// ----------------------------------------------------------------
// Name:		SetIndexBuffer
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetIndexBuffer(const uint16 *_pData, int _Count)
{
	m_IndexCount = _Count;
	m_pIndexBuffer = _pData;
}

// ----------------------------------------------------------------
// Name:		SetVertexBuffer
// Description: None
// ----------------------------------------------------------------
void CVertexBuffer::SetVertexBuffer(const fp32 *_pData, int _Components, int _Count)
{
	m_VertexCount = _Count;
	m_VertexComponents = _Components;
	m_pVertexBuffer = _pData;
}
