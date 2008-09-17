// ----------------------------------------------------------------
// File: guirenderadapter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIRENDERADAPTER
#define FRAMEWORK_GUIRENDERADAPTER

#include <framework/base/base.h>
#include <framework/graphics/texture.h>

namespace NFramework
{
	class CGuiSkin;
	class CBitmapFont;

	class CGuiRenderAdapter
	{
	public:
		virtual ~CGuiRenderAdapter() { }

		virtual void Reset() { }
		virtual void ResetClipBounds() pure;

		virtual void SetBlankTexture() pure;
		virtual void SetTexture(const CTextureSPtr &) pure;
		virtual void SetAdditiveColor(const ivec4 &Color) pure;
		virtual void SetModulationColor(const ivec4  &Color) pure;

		virtual void SetClipBounds(const ivec2 &Min, const ivec2 &Max) pure;
		virtual void SetTranslation(const ivec2 &Translation) pure;

		virtual void DrawText(const CBitmapFont &, int x, int y, const CString &) pure;
		virtual void DrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;

		virtual int  CreateDrawBuffer(const ivec2 &Size) pure;
		virtual void DestroyDrawBuffer(int Handle) pure;
		virtual void SetDrawBuffer(int Handle) pure;
		virtual void SetMainDrawBuffer() pure;

		// Helper functions
		void DrawText(const CBitmapFont &Font, const ivec2 &Position, const CString &Text) { DrawText(Font, Position.x, Position.y, Text); }
	};
}

#endif
