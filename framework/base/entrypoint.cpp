// ----------------------------------------------------------------
// File: entrypoint.cpp
// Note: Initializes the framework base
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glfw/include/GL/glfw.h>

#include <framework/base/system.h>
#include <framework/base/memorymanager.h>

using namespace NFramework;

#pragma init_seg(lib)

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
} GlobalInitializer __attribute__ ((init_priority (101)));
