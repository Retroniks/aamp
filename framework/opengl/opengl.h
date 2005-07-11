// ----------------------------------------------------------------
// File: opengl.h
//
// (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __OPENGL_H__
#define __OPENGL_H__

#if defined(FOO_PLATFORM_WIN32)

	#define WIN32_LEAN_AND_MEAN
	#define VC_EXTRALEAN

	#include <windows.h>
	#include <GL/gl.h>
	#include <GL/glu.h>

	// Evil windows.h ..
	#undef LoadImage
	#undef SendMessage
	#undef GetCharWidth
	#undef RGB

#else

	#include <GL/gl.h>
	#include <GL/glu.h>

#endif

#endif
