// ----------------------------------------------------------------
// File: subsystem.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "system.h"
#include "subsystem.h"

// ----------------------------------------------------------------
// Function:	FSubsystem
// Description:	N/A
// ----------------------------------------------------------------
FSubsystem::FSubsystem() : m_pSystem(&FSystem::GetInstance())
{
	m_pSystem->AddSubsystem(this);
}

// ----------------------------------------------------------------
// Function:	~FSubsystem
// Description:	N/A
// ----------------------------------------------------------------
FSubsystem::~FSubsystem()
{
	m_pSystem->RemoveSubsystem(this);
}
