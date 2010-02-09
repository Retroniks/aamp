// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_BUTTON
#define FRAMEWORK_GTK_BUTTON

#include <framework/base/registry.h>
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	class CGTK_Button;

	typedef TWeakPtr<CGTK_Button> CButtonWP;
	typedef TSharedPtr<CGTK_Button> CButtonSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ButtonLook_Standard
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ButtonLook_Standard : public CGTK_ElementLook
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data);
		ivec2 GetSize() const { return m_SkinPart_ButtonUp.GetSize(); }

		CGTK_SkinPart m_SkinPart_ButtonUp;
		CGTK_SkinPart m_SkinPart_ButtonDown;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ButtonLook_Toggle
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ButtonLook_Toggle : public CGTK_ButtonLook_Standard
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ButtonLook_Tab
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ButtonLook_Tab : public CGTK_ButtonLook_Standard
	{
	public:
		static CGTK_ElementLook* Create(const CGTK_Skin *);
		void Draw(CCanvas *, CGTK_Skin *, const ivec2 &Position, const ivec2 &Size, uint32 Data);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ButtonEvent_Click
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ButtonEvent_Click : public CGTK_Event
	{
	public:
		CGTK_ButtonEvent_Click(CGTK_ElementSP Source, bool bDown) : CGTK_Event(Source), m_bDown(bDown) { }

		bool IsDown() const { return m_bDown; }

	private:
		bool m_bDown;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Button
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Button : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_Button, CGTK_Element);

		typedef TSignal1<CGTK_ButtonEvent_Click> CSignalClick;

	public:
		enum EType
		{
			TYPE_STANDARD,
			TYPE_TOGGLE,
			TYPE_TAB,
			MAX_TYPES
		};

	public:
		CGTK_Button(EType Type = TYPE_STANDARD);
		virtual ~CGTK_Button() { }

		void			Initialize();
		void			SetProperties(const CRegistry &);
		void			Draw();

		void			SetText(const CString &Text)	{ m_Text = Text; }
		void			SetDown(bool bDown)				{ m_bDown = bDown; }
		EType			GetType()				const	{ return m_Type; }
		const CString&	GetText()				const	{ return m_Text; }

		CSignalClick	Signal_OnClick;

	protected:
		void			CreateLook();

		bool			OnMouseClick(const CMouse &, int);
		bool			OnMouseRelease(const CMouse &, int);
		void			OnMouseEnter(const CMouse &);
		void			OnMouseLeave(const CMouse &);

	protected:
		bool			m_bDown;
		EType			m_Type;
		CString			m_Text;

		CGTK_SkinPart	m_SkinPart_ButtonUp;
		CGTK_SkinPart	m_SkinPart_ButtonDown;
	};
}

#endif
