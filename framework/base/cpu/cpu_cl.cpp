// ----------------------------------------------------------------
// File: cpu_cl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_COMPILER_CL

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Function:	SetFlags
// Description:	N/A
// ----------------------------------------------------------------
void FCpu::Thread::SetFlags(uint32 Flags)
{
#if defined(_M_X64) || defined(_M_IX86)
	_MM_SET_FLUSH_ZERO_MODE((Flags & FLAG_FTZ) ? _MM_FLUSH_ZERO_ON : _MM_FLUSH_ZERO_OFF);
	_MM_SET_DENORMALS_ZERO_MODE((Flags & FLAG_FTZ) ? _MM_DENORMALS_ZERO_ON : _MM_DENORMALS_ZERO_OFF);
#elif defined(_M_ARM64)
	uint64 Fpcr = _ReadStatusReg(ARM64_FPCR);
	if (Flags & FLAG_FTZ)
		Fpcr |= (1ULL << 24);
	else
		Fpcr &= ~(1ULL << 24);
	_WriteStatusReg(ARM64_FPCR, Fpcr);
#endif
}

// ----------------------------------------------------------------
// Function:	GetFlags
// Description:	N/A
// ----------------------------------------------------------------
uint32 FCpu::Thread::GetFlags()
{
	uint32 Flags = 0;
#if defined(_M_X64) || defined(_M_IX86)
	if (_MM_GET_FLUSH_ZERO_MODE() == _MM_FLUSH_ZERO_ON)
		Flags |= FLAG_FTZ;
#elif defined(_M_ARM64)
	uint64 Fpcr = _ReadStatusReg(ARM64_FPCR);
	if (Fpcr & (1ULL << 24))
		Flags |= FLAG_FTZ;
#endif
	return Flags;
}

#endif
