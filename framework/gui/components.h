// ----------------------------------------------------------------
// File: components.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_COMPONENTS
#define FRAMEWORK_GUI_COMPONENTS

#include "gui.h"

namespace NFramework
{
	//
	// Window
	//
	class CWindow : public CGui::CComponent
	{
	public:
		CWindow();
		CWindow(const char *pTitle, int x, int y, int w, int h);
		virtual ~CWindow() { }

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);
		void			DrawText(const CSkin &);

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

		CSkin::CImage	m_FormImage;
	};

	//
	// Label
	//
	class CLabel : public CGui::CComponent
	{
	public:
		CLabel(const char *pText, int x, int y);

		void			DrawText(const CSkin &);

	protected:
		const char*		m_pText;
	};

	//
	// Button
	//
	class CButton : public CGui::CComponent
	{
	public:
		CButton();
		CButton(const char *pText, int x, int y, int w);
		virtual ~CButton() { }

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);
		void			DrawText(const CSkin &);

	protected:
		void			OnMouseDown(const ivec2 &, int);
		void			OnMouseUp(const ivec2 &, int);
		void			OnMouseEnter();
		void			OnMouseLeave();

		uint8			m_ButtonStatus;
		const char*		m_pText;

		CSkin::CImage 	m_ButtonUpImage;
		CSkin::CImage 	m_ButtonDownImage;
	};

	//
	// Switch Button
	//
	class CSwitchButton : public CButton
	{
	public:
		CSwitchButton();
		CSwitchButton(const char *pText, int x, int y, int w);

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
	class CArrowButton : public CGui::CComponent
	{
	public:
		CArrowButton();
		CArrowButton(int x, int y);

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);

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
	class CLevelControl : public CGui::CComponent
	{
	public:
		CLevelControl();
		CLevelControl(const char *pText, int x, int y);

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);
		void			DrawText(const CSkin &);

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
	class CScrollBar : public CGui::CComponent
	{
	public:
		CScrollBar();
		virtual ~CScrollBar() { }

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
	class CHScrollBar : public CScrollBar
	{
	public:
		CHScrollBar(int x, int y, int w);

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);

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
	class CVScrollBar : public CScrollBar
	{
	public:
		CVScrollBar(int x, int y, int h);

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);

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
	class CListView : public CGui::CComponent
	{
	public:
		class IItemList
		{
		public:
			virtual int32 Length() pure;
			virtual TVector<CString> CollectItemStrings() pure;
		};

		CListView(int x, int y, int w, int h);

		void			Initialize(const CSkin &);
		void			Draw(const CSkin &);
		void			DrawText(const CSkin &);

		void			Clear();
		void			AddItem(const CString &Item);
		void			RemoveItem(int Index);
		int16			GetNumItems()												const	{ return m_Items.GetLength(); }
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

		TVector<CString> m_Items;
		TSharedPtr<CVScrollBar>	m_Scroll;
	};
}

#endif
