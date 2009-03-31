// ----------------------------------------------------------------
// File: animatedtexture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "texture.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	AddFrame
// Description: None
// ----------------------------------------------------------------
CAnimatedTexture::CAnimatedTexture()
{
	m_Framerate = 1;
	m_CurrentFrame = 0;
}

// ----------------------------------------------------------------
// Function:	SetFramerate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::SetFramerate(fp32 Framerate)
{
	m_Framerate = Framerate;
}

// ----------------------------------------------------------------
// Function:	AddFrame
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::AddFrame(const CTextureBase *pFrame)
{
	m_Frames.PushBack(pFrame);
}

// ----------------------------------------------------------------
// Function:	Animate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Animate(fp32 ElapsedTime)
{
	if (m_Frames.IsEmpty())
		return;

	m_CurrentFrame = int(m_Framerate * ElapsedTime) % m_Frames.GetSize();
}

// ----------------------------------------------------------------
// Function:	Bind
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Bind(int Unit) const
{
	if (m_Frames.IsEmpty())
		return;

	m_Frames[m_CurrentFrame]->Bind(Unit);
}
