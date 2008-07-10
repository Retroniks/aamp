// ----------------------------------------------------------------
// File: base.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE
#define FRAMEWORK_BASE

#define pure					= 0

// Global constants
const float	Pi					= 3.14159265f;

// Types
typedef signed char             int8;
typedef signed short int        int16;
typedef signed int              int32;
typedef signed long long int    int64;

typedef unsigned int            uint;
typedef unsigned char           uint8;
typedef unsigned short int      uint16;
typedef unsigned int            uint32;
typedef unsigned long long int  uint64;

typedef float					fp32;
typedef double					fp64;

//
// Debug utilities
//
#if defined(COMPILER_CL)
	#define DebugBreak() __debugbreak();
#else
	#define DebugBreak() *((int*)0x0) = 0;
#endif

#ifndef CONF_FINAL
	void AssertMessage(const char *pStatementString, const char *pFile, int Line);
	#define Assert(s) if((s) == false) { AssertMessage(#s, __FILE__, __LINE__); DebugBreak() }
#else
	#define Assert(s)
#endif

//
// Common functions
//
template<class T1, class T2> inline T1 Min(const T1& rValue1, const T2& rValue2)
{ return (rValue1 < rValue2 ? rValue1 : rValue2); }

template<class T1, class T2> inline T1 Max(const T1& rValue1, const T2& rValue2)
{ return (rValue1 > rValue2 ? rValue1 : rValue2); }

template<class T1, class T2, class T3> inline T1 Clamp(T1 Value, T2 Min, T3 Max)
{ return Value < Min ? Min : (Value > Max ? Max : Value); }

template<class T> inline T Saturate(T Value)
{ return Value < 0 ? 0 : (Value > 1 ? 1 : Value); }

#define SafeDelete(p)			{ if (p) { delete p; p = 0x0; } }
#define SafeArrayDelete(p)		{ if (p) { delete [] p; p = 0x0; } }
#define TOUCH_CLASS(Class)		extern void Touch_##Class(); class CClassTouch_##Class { public: CClassTouch_##Class() { Touch_##Class(); } }; CClassTouch_##Class g_ClassTouch_##Class;

//
// Dependencies
//
#include "memorymanager.h"

#endif
