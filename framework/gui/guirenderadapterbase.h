// ----------------------------------------------------------------
// File: guirenderadapterbase.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIRENDERADAPTERBASE
#define FRAMEWORK_GUIRENDERADAPTERBASE

#include <framework/base/base.h>

namespace NFramework
{
	class CGuiSkin;

	class CGuiRenderAdapterBase
	{
	public:
		virtual ~CGuiRenderAdapterBase() { }

		virtual void SetSkin(const CGuiSkin *) pure;
		virtual void SetTranslation(int x, int y) pure;
		virtual void SetColorModulation(int r, int g, int b) pure;
		virtual void ResetTranslation()	{ SetTranslation(0, 0); }
		virtual void ResetColorModulation()	{ SetColorModulation(255, 255, 255); }

		virtual void DrawRectangle(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
	};
}

#endif
