// ----------------------------------------------------------------
// File: debug.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Breakpoint
#if defined F_COMPILER_CL
#	define F_BREAKPOINT				__debugbreak()
#elif defined F_COMPILER_CLANG
#	define F_BREAKPOINT				__builtin_debugtrap()
#elif defined F_COMPILER_GCC
#	define F_BREAKPOINT				__builtin_trap() // unrecoverable
#else
#	error "F_BREAKPOINT not defined for this compiler"
#endif

// Analysis assume (inform analyzer that the expression evaluates to true)
#if defined F_ANALYZE && defined F_COMPILER_CL
#	include <stddef.h>
#	define F_ANALYSIS_ASSUME(p)		__analysis_assume(p)
#elif defined F_ANALYZE && defined F_COMPILER_CLANG
	void ClangAnalyzerNoReturn() 	__attribute__((analyzer_noreturn));
#	define F_ANALYSIS_ASSUME(p)		do { if (!(p)) ClangAnalyzerNoReturn(); } while (0)
#else
#	define F_ANALYSIS_ASSUME(p)
#endif

// Assume (inform optimizer and analyzer that the expression evaluates to true)
#if __has_cpp_attribute(assume)
#	define F_ASSUME(p) 				[[assume(p)]]
#elif defined F_COMPILER_CL
#	define F_ASSUME(p)				__assume(p)
#elif defined F_COMPILER_CLANG
#	define F_ASSUME(p)				__builtin_assume(p)
#else
#	define F_ASSUME(p)
#endif

// Assert
bool FAssertDebuggerPresent();
void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line);
F_INLINE constexpr bool FVerifyPassthrough(bool Value) { return Value; }

#if defined F_ENABLE_ASSERT
#	define F_ASSERT(p)				do { F_ANALYSIS_ASSUME(p); if (!(p)) { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (0)
#	define F_ASSERT_MSG(p, m)		do { F_ANALYSIS_ASSUME(p); if (!(p)) { FAssertHandler(#p, m, __FILE__, __FUNCTION__, __LINE__); if(FAssertDebuggerPresent()) F_BREAKPOINT; } } while (0)
#	define F_VERIFY(p)				((p) ? true : (FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__), (FAssertDebuggerPresent() ? (F_BREAKPOINT, false) : false)))
#	define F_VERIFY_MSG(p, m)		((p) ? true : (FAssertHandler(#p, m, __FILE__, __FUNCTION__, __LINE__), (FAssertDebuggerPresent() ? (F_BREAKPOINT, false) : false)))
#else
#	define F_ASSERT(p)				(void)0
#	define F_ASSERT_MSG(p, m)		(void)0
#	define F_VERIFY(p)				FVerifyPassthrough(bool{p})
#	define F_VERIFY_MSG(p, m)		FVerifyPassthrough(bool{p})
#endif

#define F_ASSERT_ALIGNED_16(p)		F_ASSERT_MSG((pint(p) & 15) == 0, #p " is not 16-byte aligned")
#define F_ASSERT_STATIC(p)			static_assert(p, #p)
#define F_ASSERT_STATIC_MSG(p, m)	static_assert(p, m)

// Unused
#define F_UNUSED					[[maybe_unused]]

// Run-time errors, release leaves out the function name so template signatures are not embedded in the executable
#if defined F_RELEASE
#	define F_ERROR_OUTOFMEMORY		{ FLog::Error("Out of memory"); F_BREAKPOINT; }
#	define F_ERROR_NOTIMPLEMENTED	{ FLog::Error("Not implemented"); F_BREAKPOINT; }
#else
#	define F_ERROR_OUTOFMEMORY		{ FLog::Error("Out of memory at '%s'", __FUNCTION__); F_BREAKPOINT; }
#	define F_ERROR_NOTIMPLEMENTED	{ FLog::Error("'%s' not implemented", __FUNCTION__); F_BREAKPOINT; }
#endif

// Print constants as a compile-time error
template <int N> struct FCompilePrintConstant;
#define F_COMPILE_PRINT_SIZEOF(x) FCompilePrintConstant<sizeof(x)> SizeOfPrinter_##x
#define F_COMPILE_PRINT_CONSTANT(x) FCompilePrintConstant<sizeof(x)> ConstantPrinter
