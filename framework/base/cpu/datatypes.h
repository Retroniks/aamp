// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: datatypes.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

// Assume int and uint is atlest 32 bits
//
// fint		- Filesystem integer
// pint		- Pointer-sized integer
// bint		- Boolean integer
// fp32		- 32-bit floating point
// fp64		- 64-bit floating point

#if defined F_COMPILER_CL
	typedef signed __int8             			int8;
	typedef signed __int16			  			int16;
	typedef signed __int32             			int32;
	typedef signed __int64		    			int64;
	typedef unsigned int            			uint;
	typedef unsigned __int8           			uint8;
	typedef unsigned __int16	      			uint16;
	typedef unsigned __int32           			uint32;
	typedef unsigned __int64		  			uint64;
	typedef unsigned long 						puint;
	typedef signed long							pint;
#elif defined F_COMPILER_GCC
#	include <cstdint>

	typedef signed int8_t             			int8;
	typedef signed int16_t			  			int16;
	typedef signed int32_t             			int32;
	typedef signed int64_t		    			int64;
	typedef unsigned int            			uint;
	typedef unsigned int8_t           			uint8;
	typedef unsigned int16_t      				uint16;
	typedef unsigned int32_t           			uint32;
	typedef unsigned int64_t	  				uint64;
	typedef unsigned long 						puint;
	typedef signed long	 						pint;
#else
#	error "Unsupported compiler"
#endif

typedef int										bint;
typedef int64									fint;
typedef float									fp32;
typedef double									fp64;

#if defined F_PLATFORM_LINUX
	typedef unsigned int						size_t;		// STD C++ type
#elif defined F_PLATFORM_OSX
	typedef unsigned long						size_t;		// STD C++ type
#endif