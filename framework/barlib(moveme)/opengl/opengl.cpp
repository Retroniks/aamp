// ----------------------------------------------------------------
// File: opengl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "glfw/glfw.h"
#include "opengl.h"

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
bool Initialize(int Width, int Height, int ColorBits, int DepthBits, int StencilBits)
{
	glfwInit();

	int ColorChannelBits[4];

	switch (ColorBits)
	{
		case 16:
			ColorChannelBits[0] = 5;
			ColorChannelBits[1] = 6;
			ColorChannelBits[2] = 5;
			ColorChannelBits[3] = 0;
			break;

		case 24:
			ColorChannelBits[0] = 8;
			ColorChannelBits[1] = 8;
			ColorChannelBits[2] = 8;
			ColorChannelBits[3] = 0;
			break;

		case 32:
			ColorChannelBits[0] = 8;
			ColorChannelBits[1] = 8;
			ColorChannelBits[2] = 8;
			ColorChannelBits[3] = 8;
			break;
	}

	if (!glfwOpenWindow(Width, Height, ColorChannelBits[0], ColorChannelBits[1], ColorChannelBits[2], ColorChannelBits[3], DepthBits, StencilBits, GLFW_WINDOW))
	{
		glfwTerminate();
		return false;
	}

	glfwDisable(GLFW_STICKY_KEYS);

	return true;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
bool Finalize()
{
	glfwTerminate();

	return true;
}
