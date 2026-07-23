// ----------------------------------------------------------------
// File: common.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/virtualfilesystem.h>
#include "common.h"

// ----------------------------------------------------------------
// Function:	AMountSave
// Description:	Mount the user preferences directory as the save drive
// ----------------------------------------------------------------
bool AMountSave()
{
	return FVirtualFileSystem::MountSave("", "aamp");
}
