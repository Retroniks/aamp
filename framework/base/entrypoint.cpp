// ----------------------------------------------------------------
// File: entrypoint.cpp
// Note: Initializes the framework base
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>

#include <framework/base/base.h>
#include <framework/base/system.h>

using namespace NFramework;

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
		FW_ASSERT(sizeof(puint) == sizeof(void*));

		// Initialize glfw
		glfwInit();

		// Initialize memory manager
		NMemoryManager::Initialize();

#ifdef FW_PROFILE
		// Initialize profiler
		CProfiler::Initialize();
#endif
	}

	~SGlobalInitializer()
	{
#ifdef FW_PROFILE
		CProfiler::Finalize();
#endif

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
