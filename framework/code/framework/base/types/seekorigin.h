// ----------------------------------------------------------------
// File: seekorigin.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Seek origin
enum class FSeekOrigin
{
	BEGIN,	// Seek relative to beginning
	END,	// Seek relative to end
	CURRENT	// Seek relative to current position
};
