// ----------------------------------------------------------------
// File: debug.h
//
// Copyright (C) Marcus Buretorp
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

// Analysis assume (inform analyzer that the expression evaluates to true)
#if defined F_ANALYZE && defined F_COMPILER_CL
#	include <stddef.h>
#	define F_ANALYSIS_ASSUME(p)		__analysis_assume(p)
#elif defined F_ANALYZE && defined F_COMPILER_CLANG
	void ClangAnalyzerNoReturn() __attribute__((analyzer_noreturn));
#	define F_ANALYSIS_ASSUME(p)		do { if (!(p)) ClangAnalyzerNoReturn(); } while (0)
#else
#	define F_ANALYSIS_ASSUME(p)
#endif

// Assume (inform optimizer and analyzer that the expression evaluates to true) 
#ifdef __has_cpp_attribute
#	if __has_cpp_attribute(assume) >= 202207L
#		define F_ASSUME(p) 			[[assume(p)]]
#	endif
#endif
#ifndef F_ASSUME
#	if defined F_COMPILER_CL
#		define F_ASSUME(p)			__assume(p)
#	elif defined F_COMPILER_CLANG
#		define F_ASSUME(p)			__builtin_assume(p)
#	else
#		define F_ASSUME(p)
#	endif
#endif

// Assert
bool FAssertDebuggerPresent();
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line);

#if defined F_ENABLE_ASSERT
#	define F_ASSERT(p)				do { F_ANALYSIS_ASSUME(p); if (!(p)) { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (0)
#	define F_ASSERT_MSG(p, m)		do { F_ANALYSIS_ASSUME(p); if (!(p)) { FAssertHandler(#p, m, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (0)
#	define F_VERIFY(p)				do { if(!(p)) { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (0)
#	define F_VERIFY_EMBED(p)		( (p) ? true : (FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__), FAssertDebuggerPresent() ? F_BREAKPOINT : 0, false) )
#else
#	define F_ASSERT(p)				F_ASSUME(p)
#	define F_ASSERT_MSG(p, m)		F_ASSUME(p)
#	define F_VERIFY(p)				(void)(p)
#	define F_VERIFY_EMBED(p)		(p)
#endif

#define F_ASSERT_ALIGNED_16(p)		F_ASSERT_MSG((pint(p) & 15) == 0, #p " is not 16-byte aligned")
#define F_ASSERT_STATIC(p)			static_assert(p, #p)

// Unused
#if defined F_COMPILER_CLANG || defined F_COMPILER_GCC
#	define F_UNUSED					__attribute__ ((unused))
#else
#	define F_UNUSED
#endif

// Run-time errors
#define F_ERROR_OUTOFMEMORY			{ FLog::Error("Out of memory at '%s'", __FUNCTION__); F_BREAKPOINT; }
#define F_ERROR_NOTIMPLEMENTED		{ FLog::Error("'%s' not implemented", __FUNCTION__); F_BREAKPOINT; }

// Print constants as a compile-time error
template <int N> struct FCompilePrintConstant;
#define F_COMPILE_PRINT_SIZEOF(x) FCompilePrintConstant<sizeof(x)> SizeOfPrinter_##x
#define F_COMPILE_PRINT_CONSTANT(x) FCompilePrintConstant<sizeof(x)> ConstantPrinter
