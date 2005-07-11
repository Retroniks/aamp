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
}

// ----------------------------------------------------------------
// Name:		SetFramerate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::SetFramerate(fp32 _Framerate)
{
	m_Framerate = _Framerate;
}

// ----------------------------------------------------------------
// Name:		AddFrame
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::AddFrame(const ITexture *_pFrame)
{
	m_Frames.InsertLast(_pFrame);
}

// ----------------------------------------------------------------
// Name:		Animate
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Animate(fp32 _ElapsedTime)
{
	if (m_Frames.Empty())
		return;

	m_CurrentFrame = int(m_Framerate * _ElapsedTime) % m_Frames.Length();
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Bind() const
{
	if (m_Frames.Empty())
		return;

	m_Frames[m_CurrentFrame]->Bind();
}
// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CAnimatedTexture::Bind(int _Unit) const
{
	if (m_Frames.Empty())
		return;

	m_Frames[m_CurrentFrame]->Bind(_Unit);
}
