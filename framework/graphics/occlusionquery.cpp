// ----------------------------------------------------------------
// File: occlusionquery.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>

#include "occlusionquery.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
COcclusionQuery::COcclusionQuery()
{
	m_hQuery = 0;
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
COcclusionQuery::~COcclusionQuery()
{
	Release();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Create()
{
	glGenQueriesARB(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Function:	Release
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Release()
{
	glDeleteQueriesARB(1, &m_hQuery);
}

// ----------------------------------------------------------------
// Function:	Begin
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::Begin()
{
	glBeginQueryARB(GL_SAMPLES_PASSED_ARB, m_hQuery);
}

// ----------------------------------------------------------------
// Function:	End
// Description: None
// ----------------------------------------------------------------
void COcclusionQuery::End()
{
	glEndQueryARB(GL_SAMPLES_PASSED_ARB);
}

// ----------------------------------------------------------------
// Function:	IsDone
// Description: None
// ----------------------------------------------------------------
bool COcclusionQuery::IsDone()
{
	int Available;

	glGetQueryObjectivARB(m_hQuery, GL_QUERY_RESULT_AVAILABLE_ARB, &Available);

	return Available != 0;
}

// ----------------------------------------------------------------
// Function:	GetResult
// Description: None
// ----------------------------------------------------------------
int32 COcclusionQuery::GetResult()
{
	int Samples;

	glGetQueryObjectivARB(m_hQuery, GL_QUERY_RESULT_ARB, &Samples);

	return Samples;
}
