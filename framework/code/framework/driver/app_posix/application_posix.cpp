// ----------------------------------------------------------------
// File: application_posix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/app/application.h>

// ----------------------------------------------------------------
// Function:	OpenConsole
// Description:	No-op on POSIX (stdout is already available)
// ----------------------------------------------------------------
bool FApplication::OpenConsole()
{
	return false;
}

// ----------------------------------------------------------------
// Function:	CloseConsole
// Description:	No-op on POSIX
// ----------------------------------------------------------------
void FApplication::CloseConsole()
{
}
