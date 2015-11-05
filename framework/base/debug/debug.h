// ----------------------------------------------------------------
// File: debug.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// Breakpoint
#if defined F_COMPILER_CL
#	define F_BREAKPOINT				__debugbreak()
#elif defined F_COMPILER_GCC || defined F_COMPILER_CLANG
#	define F_BREAKPOINT				__builtin_trap()
#else
#	error "F_BREAKPOINT not defined for this compiler"
#endif

// Assume
#ifdef F_COMPILER_CL
#	define F_ASSUME(p)				__assume(p)
#else
#	define F_ASSUME(p)				do { if (!(p)) __builtin_unreachable(); } while (false)
#endif

// Assert
bool FAssertDebuggerPresent();
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line);

#ifdef F_ENABLE_ASSERT
#	define F_ASSERT(p)				do { if(!(p)) { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (false)
#	define F_ASSERT2(p, m)			do { if(!(p)) { FAssertHandler(#p, m, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (false)
#	define F_VERIFY(p)				do { if(!(p)) { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (false)
#	define F_VERIFY_EMBED(p)		( (p) ? true : (FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__), FAssertDebuggerPresent() ? F_BREAKPOINT : 0, false) )
#else
#	define F_ASSERT(p)				F_ASSUME(p)
#	define F_ASSERT2(p, m)			F_ASSUME(p)
#	define F_VERIFY(p)				(void)(p)
#	define F_VERIFY_EMBED(p)		(p)
#endif

#define F_ASSERT_STATIC(p)			static_assert(p, #p) //typedef int _staticassert_test[p?1:-1]
//#define F_ASSERT_ONCE(p)			if(!(p)) { static bool bBreak=true; if(bBreak) { bBreak=false; F_ASSERT(p); } }
//#define F_ASSERT2_ONCE(p, m)		if(!(p)) { static bool bBreak=true; if(bBreak) { bBreak=false; F_ASSERT2(p, Mess); } }

#define F_ASSERT_ALIGNED_16(p)		F_ASSERT2((pint(p) & 15) == 0, #p " is not 16-byte aligned")

// Unused
#if defined F_COMPILER_CLANG || defined F_COMPILER_GCC
#	define F_UNUSED					__attribute__ ((unused))
#else
#	define F_UNUSED
#endif

// Run-time errors
#define F_ERROR_OUTOFMEMORY			{ FLog::Error("Out of memory at '%s'\n", __FUNCTION__); F_BREAKPOINT; }
#define F_ERROR_NOTIMPLEMENTED		{ FLog::Error("'%s' not implemented\n", __FUNCTION__); F_BREAKPOINT; }

// Print constants as a compile-time error
template <int N> struct FCompilePrintConstant;
#define F_COMPILE_PRINT_SIZEOF(x) FCompilePrintConstant<sizeof(x)> SizeOfPrinter_##x
#define F_COMPILE_PRINT_CONSTANT(x) FCompilePrintConstant<sizeof(x)> ConstantPrinter
