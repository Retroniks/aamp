// ----------------------------------------------------------------
// File: occlusion_query.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/opengl/device.h>
#include "occlusion_query.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
COcclusionQuery::COcclusionQuery()
{
	m_hQuery = 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
COcclusionQuery::~COcclusionQuery()
{
	Release();
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Create()
{
	g_pGLDevice->OQ_CreateHandles(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Release()
{
	g_pGLDevice->OQ_DeleteHandles(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Name:		Begin
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Begin()
{
	g_pGLDevice->OQ_BeginQuery(ESamplesPassed,m_hQuery);
}

// ----------------------------------------------------------------
// Name:		End
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::End()
{
	g_pGLDevice->OQ_EndQuery(ESamplesPassed);
}

// ----------------------------------------------------------------
// Name:		ResultAvailable
// Description: None
// ----------------------------------------------------------------
bool COcclusionQuery::ResultAvailable()
{
	intr Available;

	g_pGLDevice->OQ_GetQueryObject(m_hQuery, EQueryResultAvailable,&Available);

	return Available != 0;
}

// ----------------------------------------------------------------
// Name:		Result
// Description: None
// ----------------------------------------------------------------
int32 COcclusionQuery::Result()
{
	uintr Samples;

	g_pGLDevice->OQ_GetQueryObject(m_hQuery,EQueryResult,&Samples);

	return Samples;
}
