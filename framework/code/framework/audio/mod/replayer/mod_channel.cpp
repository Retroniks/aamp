// ----------------------------------------------------------------
// File: mod_channel.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_channel.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::Initialize(const FModuleSong* pSong, int iChannel)
{
	FModuleVirtualChannel::Initialize(pSong, iChannel, iChannel);
}
