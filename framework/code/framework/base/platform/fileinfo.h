// ----------------------------------------------------------------
// File: fileinfo.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Struct:		FFileInfo
// Description:	File metadata
// ----------------------------------------------------------------
struct FFileInfo
{
	fint m_Size = 0;
	uint64 m_ModifiedTime = 0;
	uint64 m_ChangeId = 0;
};
