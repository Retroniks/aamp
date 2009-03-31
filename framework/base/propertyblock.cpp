// ----------------------------------------------------------------
// File: propertyblock.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "propertyblock.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	CPropertyBlock
// Description: None
// ----------------------------------------------------------------
CPropertyBlock::CPropertyBlock()
{
	m_pData = 0x0;
	m_DataSize = 0x0;
	m_bUserAllocated = false;
}

// ----------------------------------------------------------------
// Function:	~CPropertyBlock
// Description: None
// ----------------------------------------------------------------
CPropertyBlock::~CPropertyBlock()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: None
// ----------------------------------------------------------------
void CPropertyBlock::Clear()
{
	if (m_bUserAllocated == false)
		FW_SAFEARRAYDELETE(m_pData);

	m_pData = 0x0;
	m_DataSize = 0;
	m_bUserAllocated = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: None
// ----------------------------------------------------------------
void CPropertyBlock::Create(void *pData, int32 DataSize)
{
	m_pData = (uint8*)pData;
	m_DataSize = DataSize;
	m_bUserAllocated = true;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: None
// ----------------------------------------------------------------
void CPropertyBlock::Create(const CPropertyContainer &pc)
{
}
