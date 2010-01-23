// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiwindow.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_WINDOW
#define FRAMEWORK_GTK_WINDOW

#include <framework/base/registry.h>
#include "guisystem.h"
#include "guibutton.h"

namespace NFramework
{
	class CGTK_Event;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_WindowLook_Standard
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_WindowLook_Standard : public CGTK_ElementLook
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data);

		ivec2 m_CaptionOffset;

		CGTK_SkinPart m_SkinPart_Form;
		CGTK_SkinPart m_SkinPart_TitleBar;
		CGTK_SkinPart m_SkinPart_TitleBarActive;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Window
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Window : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_Window, CGTK_Element);

		typedef TSignal1<CGTK_ButtonEvent_Click> CSignalClick;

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
		CGTK_Window();
		virtual ~CGTK_Window() { }

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

		void			Close();

		void			SetSize(const ivec2 &);
		void			SetCaption(const CString &s) { m_Caption = s;}
		int				GetDrawBuffer() const { return m_DrawBuffer; }
		const CString&	GetCaption() const { return m_Caption; }

		CSignalClick	Signal_OnClose;

	protected:
		void			OnMouseLeave(const CMouse &);
		bool			OnMouseClick(const CMouse &Mouse, int);
		bool			OnMouseRelease(const CMouse &, int);
		bool			OnMouseMove(const CMouse &);

		void			CreateDrawBuffer();

	private:
		int				m_DrawBuffer;

		EState			m_State;
		ivec2			m_MinSize;
		CString			m_Caption;
	};
}

#endif
