// ----------------------------------------------------------------
// File: occlusionquery.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include "occlusionquery.h"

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
	glGenQueriesARB(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Name:		Release
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Release()
{
	glDeleteQueriesARB(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Name:		Begin
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Begin()
{
	glBeginQueryARB(GL_SAMPLES_PASSED_ARB, m_hQuery);
}

// ----------------------------------------------------------------
// Name:		End
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::End()
{
	glEndQueryARB(GL_SAMPLES_PASSED_ARB);
}

// ----------------------------------------------------------------
// Name:		IsResultAvailable
// Description: None
// ----------------------------------------------------------------
bool COcclusionQuery::IsResultAvailable()
{
	int Available;

	glGetQueryObjectivARB(m_hQuery, GL_QUERY_RESULT_AVAILABLE_ARB, &Available);

	return Available != 0;
}

// ----------------------------------------------------------------
// Name:		GetResult
// Description: None
// ----------------------------------------------------------------
int32 COcclusionQuery::GetResult()
{
	int Samples;

	glGetQueryObjectivARB(m_hQuery, GL_QUERY_RESULT_ARB, &Samples);

	return Samples;
}
