// ----------------------------------------------------------------
// File: entrypoint.cpp
// Note: Initializes the framework base
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glfw/include/GL/glfw.h>
#include "memorymanager.h"

using namespace NFramework;

#pragma init_seg(lib)

class SGlobalInitializer
{
public:
	SGlobalInitializer()
	{
		glfwInit();
		NMemoryManager::Initialize();
	}

	~SGlobalInitializer()
	{
		NMemoryManager::Finalize();
		glfwTerminate();
	}
};

SGlobalInitializer GlobalInitializer;

int a;
int b;
