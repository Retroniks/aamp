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
		ivec2			m_SnapDistance;
		CString			m_Caption;

		CGuiSkin::CImage m_FormImage;
	};

	//
	// Label
	//
	class CGuiLabel : public CGuiElement
	{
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
	// Scroll Bar
	//
	class CGuiScrollBar : public CGuiElement
	{
	public:
		CGuiScrollBar();
		virtual ~CGuiScrollBar() { }

		void			SetProperties(const CPropertyContainer &);

		void			SetMaxValue(int MaxValue)												{ m_MaxValue = Max(MaxValue, 1); }
		void			SetCurValue(int CurValue)												{ m_CurValue = CurValue; }

		int				GetMaxValue()													const	{ return m_MaxValue; }
		int				GetCurValue()													const	{ return m_CurValue; }

	protected:
		int				m_MaxValue;
		int				m_CurValue;
	};

	//
	// Horizontal Scroll Bar
	//
	class CGuiHorizontalScrollBar : public CGuiScrollBar
	{
		enum EButton
		{
			BUTTON_NONE,
			BUTTON_FIRST_LEFT,
			BUTTON_FIRST_RIGHT,
			BUTTON_SECOND_LEFT,
			BUTTON_SECOND_RIGHT,
			BUTTON_SLIDER
		};

	public:
		CGuiHorizontalScrollBar();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

	private:			
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseEnter();
		void			OnMouseLeave();

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGuiSkin::CImage 	m_LeftButtonUpImage;
		CGuiSkin::CImage 	m_LeftButtonDownImage;
		CGuiSkin::CImage 	m_RightButtonUpImage;
		CGuiSkin::CImage 	m_RightButtonDownImage;
		CGuiSkin::CImage 	m_SliderUpImage;
		CGuiSkin::CImage 	m_SliderDownImage;
		CGuiSkin::CImage 	m_FillImage;
	};

	//
	// Vertical Scroll Bar
	//
	class CGuiVerticalScrollBar : public CGuiScrollBar
	{
		enum EButton
		{
			BUTTON_NONE,
			BUTTON_FIRST_UP,
			BUTTON_FIRST_DOWN,
			BUTTON_SECOND_UP,
			BUTTON_SECOND_DOWN,
			BUTTON_SLIDER
		};

	public:
		CGuiVerticalScrollBar();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);

	private:			
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseEnter();
		void			OnMouseLeave();

		int				GetValueFromPoint(int p);

	private:
		EButton			m_PressedButton;

		CGuiSkin::CImage 	m_UpButtonUpImage;
		CGuiSkin::CImage 	m_UpButtonDownImage;
		CGuiSkin::CImage 	m_DownButtonUpImage;
		CGuiSkin::CImage 	m_DownButtonDownImage;
		CGuiSkin::CImage 	m_SliderUpImage;
		CGuiSkin::CImage 	m_SliderDownImage;
		CGuiSkin::CImage 	m_FillImage;
	};

	//
	// List View
	//
	class CGuiListView : public CGuiElement
	{
	public:
		CGuiListView();

		void			Initialize(const CGuiSkin *);
		void			SetProperties(const CPropertyContainer &);
		void			Draw(const CGuiSkin *);
		void			DrawText(const CGuiSkin *);

		void			Clear();
		void			AddItem(const CString &Item);
		void			RemoveItem(int Index);
		int				GetNumItems()												const	{ return m_Items.GetSize(); }
		const int&		GetSelectedItem()											const	{ return m_SelectedItem; }
		void			SetSelectedItem(int);

	private:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseLeave();

	private:
		int				m_ButtonStatus;
		int				m_SelectedItem;
		int				m_MaxVisibleItems;

		TArray<CString> m_Items;
		TSharedPtr<CGuiVerticalScrollBar> m_Scroll;
		CGuiSkin::CImage m_Image;
	};

	//
	// Image
	//
	class CGuiImage : public CGuiElement
	{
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
