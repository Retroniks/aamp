// ----------------------------------------------------------------
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_LEVELCONTROL
#define FRAMEWORK_GUI_LEVELCONTROL

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	//
	// Level Control
	//
	class CGuiLevelControl : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiLevelControl, CGuiElement);

	public:
		CGuiLevelControl();

		void			Initialize(const CGuiSkin *);
		void			Draw(const CGuiSkin *);
		void			DrawText(const CGuiSkin *);

		void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16			GetMaxValue()												const	{ return m_MaxValue; }
		int16			GetCurValue()												const	{ return m_CurValue; }

	protected:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

	private:
		int16			m_MaxValue;
		int16			m_CurValue;

		uint8			m_ButtonStatus;
		CString			m_Text;

		CGuiSkin::CImage m_Image;
	};
}

#endif
