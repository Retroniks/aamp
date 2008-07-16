// ----------------------------------------------------------------
// File: guirenderadapter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIRENDERADAPTER
#define FRAMEWORK_GUIRENDERADAPTER

#include <framework/base/base.h>

namespace NFramework
{
	class CGuiSkin;

	class CGuiRenderAdapter
	{
	public:
		virtual ~CGuiRenderAdapter() { }

		virtual void SetSkin(CGuiSkin *) pure;
		virtual void SetTranslation(int x, int y) pure;
		virtual void SetColorModulation(float r, float g, float b) pure;
		virtual void ResetTranslation()	{ SetTranslation(0, 0); }
		virtual void ResetColorModulation()	{ SetColorModulation(1.0f, 1.0f, 1.0f); }

		virtual void DrawRectangle(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
	};
}

#endif
