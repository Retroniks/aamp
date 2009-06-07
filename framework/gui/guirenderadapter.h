// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guirenderadapter.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUIRENDERADAPTER
#define FRAMEWORK_GUIRENDERADAPTER

#include <framework/base/base.h>
#include <framework/base/string.h>
#include <framework/graphics/texture.h>

namespace NFramework
{ 
	class CBitmapFont;

	namespace NGui
	{
		class CSkin;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CRenderAdapter
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CRenderAdapter
		{
		public:
			virtual ~CRenderAdapter() { }

			virtual void Reset() pure;

			virtual void PushClipBounds(const ivec2 &MinClip, const ivec2 &MaxClip) pure;
			virtual void PopClipBounds() pure;

			virtual void SetTexture(const CTextureSP &) pure;
			virtual void SetAddColor(const ivec4 &Color) pure;
			virtual void SetMulColor(const ivec4 &Color) pure;
			virtual void SetAlphaBlend(bool bAlphaBlend) pure;
			virtual void SetTranslation(const ivec2 &Translation) pure;

			virtual void DrawText(const CBitmapFont &, const ivec2 &Position, const char *pText) pure;
			virtual void DrawRect(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1) pure;
			virtual void DrawLine(int x0, int y0, int x1, int y1, const ivec4 &Color) pure;

			virtual int  CreateDrawBuffer(const ivec2 &Size) pure;
			virtual void DestroyDrawBuffer(int Handle) pure;
			virtual void SetDrawBuffer(int Handle) pure;
			virtual void SetMainDrawBuffer() pure;

			// Helper functions
			void DrawText(const CBitmapFont &Font, const ivec2 &Position, const CString &Text) { DrawText(Font, Position, Text.GetPtr()); }
		};
	}
}

#endif
