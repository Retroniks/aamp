// ----------------------------------------------------------------
// File: components.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_COMPONENTS
#define FRAMEWORK_GUI_COMPONENTS

#include "guisystem.h"

namespace NFramework
{
	//
	// Window
	//
	class CGuiWindow : public CGuiElement
	{
	public:
		CGuiWindow();
		CGuiWindow(const char *pTitle, int x, int y, int w, int h);
		virtual ~CGuiWindow() { }

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);
		void			DrawText(const CGuiSkin &);

		void			SetMovable(bool b) { m_Movable = b; }
		void			SetResizable(bool b) { m_Movable = b; }

	protected:
		enum
		{
			FLAG_MOVABLE	= 0x1,
			FLAG_RESIZABLE	= 0x2
		};

		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

		bool			m_CanMove : 1;
		bool			m_Movable : 1;
		bool			m_Resizable : 1;
		
		const char*		m_pTitle;

		CGuiSkin::CImage	m_FormImage;
	};

	//
	// Label
	//
	class CGuiLabel : public CGuiElement
	{
	public:
		CGuiLabel(const char *pText, int x, int y);

		void			DrawText(const CGuiSkin &);

	protected:
		const char*		m_pText;
	};

	//
	// Button
	//
	class CGuiButton : public CGuiElement
	{
	public:
		CGuiButton();
		CGuiButton(const char *pText, int x, int y, int w);
		virtual ~CGuiButton() { }

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);
		void			DrawText(const CGuiSkin &);

	protected:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();

		uint8			m_ButtonStatus;
		const char*		m_pText;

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
		CGuiSwitchButton(const char *pText, int x, int y, int w);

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
		CGuiArrowButton(int x, int y);

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);

	private:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();

		uint8			m_ButtonStatus;
	};

	//
	// Level Control
	//
	class CGuiLevelControl : public CGuiElement
	{
	public:
		CGuiLevelControl();
		CGuiLevelControl(const char *pText, int x, int y);

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);
		void			DrawText(const CGuiSkin &);

		void			SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void			SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16			GetMaxValue()												const	{ return m_MaxValue; }
		int16			GetCurValue()												const	{ return m_CurValue; }

	protected:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

		int16			m_MaxValue;
		int16			m_CurValue;

		uint8			m_ButtonStatus;
		const char*		m_pText;
	};

	//
	// Scroll Bar
	//
	class CGuiScrollBar : public CGuiElement
	{
	public:
		CGuiScrollBar();
		virtual ~CGuiScrollBar() { }

		void			SetMaxValue(int16 MaxValue)												{ m_MaxValue = Max(MaxValue, 1); }
		void			SetCurValue(int16 CurValue)												{ m_CurValue = CurValue; }

		int16			GetMaxValue()													const	{ return m_MaxValue; }
		int16			GetCurValue()													const	{ return m_CurValue; }

	protected:
		int16			m_MaxValue;
		int16			m_CurValue;
		uint8			m_ButtonStatus;
	};

	//
	// Horizontal Scroll Bar
	//
	class CGuiHorizontalScrollBar : public CGuiScrollBar
	{
	public:
		CGuiHorizontalScrollBar(int x, int y, int w);

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);

	private:			
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseEnter();
		void			OnMouseLeave();

		int				GetValueFromPoint(int p);
	};

	//
	// Vertical Scroll Bar
	//
	class CGuiVertcalScrollBar : public CGuiScrollBar
	{
	public:
		CGuiVertcalScrollBar(int x, int y, int h);

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);

	private:			
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseEnter();
		void			OnMouseLeave();

		int				GetValueFromPoint(int p);
	};

	//
	// List View
	//
	class CGuiListView : public CGuiElement
	{
	public:
		CGuiListView(int x, int y, int w, int h);

		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);
		void			DrawText(const CGuiSkin &);

		void			Clear();
		void			AddItem(const CString &Item);
		void			RemoveItem(int Index);
		int16			GetNumItems()												const	{ return m_Items.GetSize(); }
		const int16&	GetSelectedItem()											const	{ return m_SelectedItem; }
		void			SetSelectedItem(int);

	private:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void			OnMouseLeave();

		int8			m_ButtonStatus;

		int16			m_SelectedItem;
		int16			m_MaxVisibleItems;

		TArray<CString> m_Items;
		TSharedPtr<CGuiVertcalScrollBar> m_Scroll;
	};

	//
	// Image
	//
	class CGuiImage : public CGuiElement
	{
	public:
		void			Initialize(const CGuiSkin &);
		void			Draw(const CGuiSkin &);

		void			SetImage(const CTextureSPtr &Image) { m_Image = Image; }

	private:
		CTextureSPtr	m_Image;
	};
}

#endif
