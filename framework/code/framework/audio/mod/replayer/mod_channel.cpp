// ----------------------------------------------------------------
// File: mod_channel.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_channel.h"

// ----------------------------------------------------------------
// Function:	FModuleChannel
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel::FModuleChannel()
{
	m_iLastInstrument = -1;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::Initialize(const FModuleSong* pSong, int iChannel)
{
	FModuleVirtualChannel::Initialize(pSong, iChannel, iChannel);
}
