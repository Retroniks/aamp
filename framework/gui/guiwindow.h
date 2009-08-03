// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_WINDOW
#define FRAMEWORK_GUI_WINDOW

#include <framework/base/propertycontainer.h>
#include "guisystem.h"
#include "guibutton.h"

namespace NFramework
{
	namespace NGui
	{
		class CGuiEvent;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CWindowLook_Standard
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CWindowLook_Standard : public CElementLook
		{
		public:
			static CElementLook* Create(const CSkin *);
			void Draw(CCanvas *, CSkin *, CElement *, uint32 Data);

			ivec2 m_CaptionOffset;

			CSkin::CSkinPart m_FormImage;
			CSkin::CSkinPart m_TitleBarImage;
			CSkin::CSkinPart m_TitleBarActiveImage;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CWindow
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CWindow : public CElement
		{
			F_RTC_DECLARE(CWindow, CElement);

			typedef TSignal1<CButtonEvent_Click> CSignalClick;

		public:
			enum EState
			{
				STATE_DEFAULT,
				STATE_MOVING,
				STATE_RESIZING
			};

			enum EFlag
			{
				FLAG_CENTERED	= F_BIT(USERFLAGS_BIT+0),
				FLAG_MOVABLE	= F_BIT(USERFLAGS_BIT+1),
				FLAG_RESIZABLE	= F_BIT(USERFLAGS_BIT+2)
			};
			
		public:
			CWindow();
			virtual ~CWindow() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			Close();

			void			SetSize(const ivec2 &);
			void			SetCaption(const CString &s) { m_Caption = s;}
			int				GetDrawBuffer() const { return m_DrawBuffer; }
			const CString&	GetCaption() const { return m_Caption; }

			CSignalClick	Signal_OnClose;

		protected:
			void			OnMouseLeave(const NInputKit::CMouseController &);
			bool			OnMouseClick(const NInputKit::CMouseController &Mouse, int);
			bool			OnMouseRelease(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);

			void			CreateDrawBuffer();

		private:
			int				m_DrawBuffer;

			EState			m_State;
			ivec2			m_MinSize;
			CString			m_Caption;
		};
	}
}

#endif
