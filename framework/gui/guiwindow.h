// ----------------------------------------------------------------
// File: guiwindow.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_WINDOW
#define FRAMEWORK_GUI_WINDOW

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		class CGuiEvent;
		class CButtonEvent;

		//
		// Window
		//
		class CWindow : public CElement
		{
			enum EState
			{
				STATE_DEFAULT,
				STATE_MOVING,
				STATE_RESIZING
			};

			FW_RTTI_SINGLE_INHERITANCE(CWindow, CElement);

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
			int				GetDrawBuffer() const { return m_DrawBuffer; }

			TSignal1<CGuiEvent> CloseSignal;

		protected:
			void			OnMouseLeave(const NInputKit::CMouseController &);
			bool			OnMouseDown(const NInputKit::CMouseController &Mouse, int);
			bool			OnMouseUp(const NInputKit::CMouseController &, int);
			bool			OnMouseMove(const NInputKit::CMouseController &);

			void			CreateDrawBuffer();

		private:
			bool			m_bMovable;
			bool			m_bResizable;

			int				m_DrawBuffer;

			EState			m_State;
			ivec2			m_MinSize;
			ivec2			m_CaptionOffset;
			CString			m_Caption;

			CSkin::CImage m_FormImage;
			CSkin::CImage m_TitleBarImage;
			CSkin::CImage m_TitleBarActiveImage;
		};
	}
}

#endif
