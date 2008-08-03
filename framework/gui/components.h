// ----------------------------------------------------------------
// File: components.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_COMPONENTS
#define FRAMEWORK_GUI_COMPONENTS

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	//
	// Window
	//
	class CGuiWindow : public CGuiElement
	{
		enum EState
		{
			STATE_DEFAULT,
			STATE_MOVING,
			STATE_RESIZING
		};

		RTTI_SINGLE_INHERITANCE(CGuiWindow, CGuiElement);

	public:
		CGuiWindow();
		virtual ~CGuiWindow() { }

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);
		void			DrawText(const CGuiSkin *);

		void			Close();

		void			SetMovable(bool b) { m_Movable = b; }
		void			SetResizable(bool b) { m_Movable = b; }

	protected:
		void			OnMouseLeave();
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

	private:
		bool			m_Movable;
		bool			m_Resizable;
		bool			m_Visible;

		EState			m_State;
		ivec2			m_MinSize;
		ivec2			m_CaptionOffset;
		CString			m_Caption;

		CGuiSkin::CImage m_FormImage;
		CGuiSkin::CImage m_TitleBarImage;
		CGuiSkin::CImage m_TitleBarActiveImage;
	};

	//
	// Label
	//
	class CGuiLabel : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiLabel, CGuiElement);

	public:
		void			DrawText(const CGuiSkin *);
		void			SetText(const CString &Text) { m_Text = Text; }

	protected:
		CString			m_Text;
	};

	//
	// Button
	//
	class CGuiButton : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiButton, CGuiElement);

	public:
		CGuiButton();
		virtual ~CGuiButton() { }

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);
		void			DrawText(const CGuiSkin *);

	protected:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();

	protected:
		int				m_ButtonStatus;
		CString			m_Text;

		CGuiSkin::CImage 	m_ButtonUpImage;
		CGuiSkin::CImage 	m_ButtonDownImage;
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
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();
	};

	//
	// Arrow Button
	//
	class CGuiArrowButton : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiArrowButton, CGuiElement);

	public:
		CGuiArrowButton();

		void			Initialize(const CGuiSkin *);
		void			Draw(const CGuiSkin *);

	private:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();

	private:
		uint8			m_ButtonStatus;
	};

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

	//
	// Image
	//
	class CGuiImage : public CGuiElement
	{
		RTTI_SINGLE_INHERITANCE(CGuiImage, CGuiElement);

	public:
		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

		void			SetImage(const CTextureSPtr &Image) { m_Image = Image; }

	private:
		CTextureSPtr	m_Image;
	};
}

#endif
