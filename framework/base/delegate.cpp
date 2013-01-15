// ----------------------------------------------------------------
// File: delegate.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "delegate.h"

static void DeleteWrapper(void* pPtr) { delete pPtr; }

// ----------------------------------------------------------------
// Function:	Delete
// Description: N/A
// ----------------------------------------------------------------
FDelegate1<void*> FDelegateUtil::Delete()
{
	return FDelegate1<void*>::StaticConstruct<DeleteWrapper>();
}
