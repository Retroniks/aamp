// ----------------------------------------------------------------
// File: entrypoint.cpp
// Note: Initializes the framework base
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>

#include <framework/base/system.h>
#include <framework/base/memorymanager.h>

using namespace NFramework;

struct SGlobalInitializer
{
	SGlobalInitializer()
	{
		glfwInit();

		NMemoryManager::Initialize();
	}

	~SGlobalInitializer()
	{
		NMemoryManager::DumpMemoryBlocks();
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
