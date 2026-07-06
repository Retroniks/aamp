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
	enum LType
	{
		FILE,
		DIRECTORY
	};

	bool IsFile() const { return m_Type == LType::FILE; }
	bool IsDirectory() const { return m_Type == LType::DIRECTORY; }

	LType m_Type = LType::FILE;
	fint m_Size = 0;
	uint64 m_ModifiedTime = 0;
	uint64 m_ChangeId = 0;
};
