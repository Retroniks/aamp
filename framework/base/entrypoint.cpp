// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: entrypoint.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>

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
		FW_ASSERT(sizeof(fp32) == 4);
		FW_ASSERT(sizeof(fp64) == 8);
		FW_ASSERT(sizeof(int8) == 1);
		FW_ASSERT(sizeof(int16) == 2);
		FW_ASSERT(sizeof(int32) == 4);
		FW_ASSERT(sizeof(int64) == 8);
		FW_ASSERT(sizeof(uint8) == 1);
		FW_ASSERT(sizeof(uint16) == 2);
		FW_ASSERT(sizeof(uint32) == 4);
		FW_ASSERT(sizeof(uint64) == 8);
		FW_ASSERT(sizeof(pint) == sizeof(void*));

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

#ifdef COMPILER_CL
	#pragma init_seg(lib)
	SGlobalInitializer GlobalInitializer;
#else
	SGlobalInitializer GlobalInitializer __attribute__ ((init_priority (101)));
#endif
