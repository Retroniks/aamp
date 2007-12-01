// ----------------------------------------------------------------
// File: animatedtexture.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "texture.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		AddFrame
// Description: None
// ----------------------------------------------------------------
CAnimatedTexture::CAnimatedTexture()
{
	m_Framerate = 1;
	m_CurrentFrame = 0;
}

// ----------------------------------------------------------------
// Name:		SetFramerate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::SetFramerate(fp32 Framerate)
{
	m_Framerate = Framerate;
}

// ----------------------------------------------------------------
// Name:		AddFrame
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::AddFrame(const ITexture *pFrame)
{
	m_Frames.InsertLast(pFrame);
}

// ----------------------------------------------------------------
// Name:		Animate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Animate(fp32 ElapsedTime)
{
	if (m_Frames.IsEmpty())
		return;

	m_CurrentFrame = int(m_Framerate * ElapsedTime) % m_Frames.GetLength();
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Bind() const
{
	if (m_Frames.IsEmpty())
		return;

	m_Frames[m_CurrentFrame]->Bind();
}
// ----------------------------------------------------------------
// Name:		BindToUnit
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::BindToUnit(int Unit) const
{
	if (m_Frames.IsEmpty())
		return;

	m_Frames[m_CurrentFrame]->BindToUnit(Unit);
}
