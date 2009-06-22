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
			void Draw(CRenderAdapter *, CSkin *, CElement *, uint32 Data);

			ivec2 m_CaptionOffset;

			CSkin::CImage m_FormImage;
			CSkin::CImage m_TitleBarImage;
			CSkin::CImage m_TitleBarActiveImage;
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
				FLAG_CENTERED = F_BIT(USERFLAGS_BIT+0)
			};
			
		public:
			CWindow();
			virtual ~CWindow() { }

			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

			void			Close();

			void			SetSize(const ivec2 &);
			void			SetMovable(bool b) { m_bMovable = b; }
			void			SetResizable(bool b) { m_bResizable = b; }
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
			bool			m_bMovable;
			bool			m_bResizable;

			int				m_DrawBuffer;

			EState			m_State;
			ivec2			m_MinSize;
			CString			m_Caption;
		};
	}
}

#endif
