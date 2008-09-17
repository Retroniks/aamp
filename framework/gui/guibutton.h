// ----------------------------------------------------------------
// File: guibutton.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_BUTTON
#define FRAMEWORK_GUI_BUTTON

#include <framework/base/propertycontainer.h>
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	//
	// Button
	//
	class CGuiButton : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiButton, CGuiElement);

	public:
		CGuiButton();
		virtual ~CGuiButton() { }

		void			Initialize();
		void			SetProperties(const CPropertyContainer &);
		void			Draw();

		TSignal1<CGuiEvent&> ClickSignal;

	protected:
		bool			OnMouseDown(const ivec2 &, int);
		bool			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter(const NInputKit::CMouseController &);
		void			OnMouseLeave(const NInputKit::CMouseController &);

	protected:
		int				m_ButtonStatus;
		CString			m_Text;

		CGuiSkin::CImage m_ButtonUpImage;
		CGuiSkin::CImage m_ButtonDownImage;
	};

	//
	// Switch Button
	//
	class CGuiSwitchButton : public CGuiButton
	{
		RTTI_SINGLE_INHERITANCE(CGuiSwitchButton, CGuiElement);

	public:
		CGuiSwitchButton();

		void			SetButtonState(int State) { m_ButtonStatus = State; }

	private:
		bool			OnMouseDown(const ivec2 &, int);
		bool			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter(const NInputKit::CMouseController &);
		void			OnMouseLeave(const NInputKit::CMouseController &);
	};

	//
	// Arrow Button
	//
	class CGuiArrowButton : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiArrowButton, CGuiElement);

	public:
		CGuiArrowButton();

		void			Initialize();
		void			Draw();

	private:
		bool			OnMouseDown(const ivec2 &, int);
		bool			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter(const NInputKit::CMouseController &);
		void			OnMouseLeave(const NInputKit::CMouseController &);

	private:
		uint8			m_ButtonStatus;
	};
}

#endif
