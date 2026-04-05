// ----------------------------------------------------------------
// File: cpu_gcc.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_COMPILER_GCC || defined F_COMPILER_CLANG

#if defined(__x86_64__) || defined(__i386__)
#	include <xmmintrin.h>
#	include <pmmintrin.h>
#endif

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Function:	SetFlags
// Description:	N/A
// ----------------------------------------------------------------
void FCpu::Thread::SetFlags(uint32 Flags)
{
#if defined(__x86_64__) || defined(__i386__)
	_MM_SET_FLUSH_ZERO_MODE((Flags & FLAG_FTZ) ? _MM_FLUSH_ZERO_ON : _MM_FLUSH_ZERO_OFF);
	_MM_SET_DENORMALS_ZERO_MODE((Flags & FLAG_FTZ) ? _MM_DENORMALS_ZERO_ON : _MM_DENORMALS_ZERO_OFF);
#elif defined(__aarch64__)
	uint64 Fpcr;
	__asm__ volatile("mrs %0, fpcr" : "=r"(Fpcr));
	if (Flags & FLAG_FTZ)
		Fpcr |= (1ULL << 24);
	else
		Fpcr &= ~(1ULL << 24);
	__asm__ volatile("msr fpcr, %0" :: "r"(Fpcr));
#elif defined(__arm__)
	uint32 Fpscr;
	__asm__ volatile("vmrs %0, fpscr" : "=r"(Fpscr));
	if (Flags & FLAG_FTZ)
		Fpscr |= (1U << 24);
	else
		Fpscr &= ~(1U << 24);
	__asm__ volatile("vmsr fpscr, %0" :: "r"(Fpscr));
#endif
}

// ----------------------------------------------------------------
// Function:	GetFlags
// Description:	N/A
// ----------------------------------------------------------------
uint32 FCpu::Thread::GetFlags()
{
	uint32 Flags = 0;
#if defined(__x86_64__) || defined(__i386__)
	if (_MM_GET_FLUSH_ZERO_MODE() == _MM_FLUSH_ZERO_ON)
		Flags |= FLAG_FTZ;
#elif defined(__aarch64__)
	uint64 Fpcr;
	__asm__ volatile("mrs %0, fpcr" : "=r"(Fpcr));
	if (Fpcr & (1ULL << 24))
		Flags |= FLAG_FTZ;
#elif defined(__arm__)
	uint32 Fpscr;
	__asm__ volatile("vmrs %0, fpscr" : "=r"(Fpscr));
	if (Fpscr & (1U << 24))
		Flags |= FLAG_FTZ;
#endif
	return Flags;
}

#endif
