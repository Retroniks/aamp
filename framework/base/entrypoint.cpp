// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: entrypoint.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/base.h>
#include <framework/base/system.h>
#include <framework/base/tracelog.h>

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		SGlobalInitializer
// Description: Initializes the framework core
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct SGlobalInitializer
{
	SGlobalInitializer()
	{
		// Safe checks		
		F_ASSERT(sizeof(fp32) == 4);
		F_ASSERT(sizeof(fp64) == 8);
		F_ASSERT(sizeof(int8) == 1);
		F_ASSERT(sizeof(int16) == 2);
		F_ASSERT(sizeof(int32) == 4);
		F_ASSERT(sizeof(int64) == 8);
		F_ASSERT(sizeof(uint8) == 1);
		F_ASSERT(sizeof(uint16) == 2);
		F_ASSERT(sizeof(uint32) == 4);
		F_ASSERT(sizeof(uint64) == 8);
		F_ASSERT(sizeof(pint) == sizeof(void*));

		// Initialize glfw
		glfwInit();

		// Initialize memory manager
		NMemoryManager::Initialize();
	}

	~SGlobalInitializer()
	{
		NMemoryManager::DumpAllocations();
		NMemoryManager::Finalize();

		glfwCloseWindow();
		glfwTerminate();
	}
};

#ifdef D_COMPILER_CL
	#pragma init_seg(lib)
	SGlobalInitializer GlobalInitializer;
#else
	SGlobalInitializer GlobalInitializer __attribute__ ((init_priority (101)));
#endif
