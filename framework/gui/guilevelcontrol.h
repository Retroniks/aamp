// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guilevelcontrol.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_LEVELCONTROL
#define FRAMEWORK_GUI_LEVELCONTROL

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CLevelControl
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CLevelControl : public CElement
		{
			F_RTC_DECLARE(CLevelControl, CElement);

		public:
			CLevelControl();

			void			Initialize();
			void			Draw();

			void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
			void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

			int16			GetMaxValue()												const	{ return m_MaxValue; }
			int16			GetCurValue()												const	{ return m_CurValue; }

		protected:
			bool			OnMouseClick(const NInputKit::CMouseController &, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);

		private:
			int16			m_MaxValue;
			int16			m_CurValue;

			uint8			m_ButtonStatus;
			CString			m_Text;

			CSkinPart		m_SkinPart;
		};
	} 
}

#endif
