// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_LEVELCONTROL
#define FRAMEWORK_GTK_LEVELCONTROL

#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_LevelControl
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_LevelControl : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_LevelControl, CGTK_Element);

	public:
		CGTK_LevelControl();

		void			Initialize();
		void			Draw();

		void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16			GetMaxValue()												const	{ return m_MaxValue; }
		int16			GetCurValue()												const	{ return m_CurValue; }

	protected:
		bool			OnMouseClick(const CMouse &, int);
		bool			OnMouseRelease(const CMouse &, int);
		bool			OnMouseMove(const CMouse &);

	private:
		int16			m_MaxValue;
		int16			m_CurValue;

		uint8			m_ButtonStatus;
		CString			m_Text;

		CGTK_SkinPart	m_SkinPart;
	};
}

#endif
