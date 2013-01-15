// ----------------------------------------------------------------
// File: datatypes.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// Assume int and uint is atlest 32 bits
//
// fint		- Filesystem integer
// pint		- Pointer-sized integer
// bint		- Boolean integer
// fp32		- 32-bit floating point
// fp64		- 64-bit floating point

#if defined F_DISALLOW_COPY_AND_ASSIGN
	typedef signed __int8             			int8;
	typedef signed __int16			  			int16;
	typedef signed __int32             			int32;
	typedef signed __int64		    			int64;
	typedef unsigned __int8           			uint8;
	typedef unsigned __int16	      			uint16;
	typedef unsigned __int32           			uint32;
	typedef unsigned __int64		  			uint64;
#	ifdef _WIN64
		typedef uint64	 						puint;
		typedef int64							pint;
#	else
		typedef uint32	 						puint;
		typedef int32							pint;
#	endif
#elif defined F_COMPILER_GCC
#	include <cstdint>

	typedef int8_t             					int8;
	typedef int16_t			  					int16;
	typedef int32_t             				int32;
	typedef int64_t		    					int64;
	typedef uint8_t           					uint8;
	typedef uint16_t      						uint16;
	typedef uint32_t           					uint32;
	typedef uint64_t	  						uint64;
	typedef unsigned int 						puint;
	typedef signed int	 						pint;
#else
#	error "Unsupported compiler"
#endif

typedef unsigned int            				uint;
typedef int										bint;
typedef int64									fint;
typedef float									fp32;
typedef double									fp64;

#if defined F_PLATFORM_LINUX
	typedef unsigned int						size_t;		// STD C++ type
#elif defined F_PLATFORM_OSX
	typedef unsigned long						size_t;		// STD C++ type
#endif