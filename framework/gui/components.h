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
	class CWindow : public CGUI::CComponent
	{
	public:
		CWindow();
		CWindow(const int8 *pTitle, int x, int y, int w, int h);
		virtual ~CWindow() { }

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);

	protected:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

		bool					m_CanMove;
		
		const int8*				m_pTitle;
	};

	//
	// Label
	//
	class CLabel : public CGUI::CComponent
	{
	public:
		CLabel(const int8 *pText, int x, int y);

		void					DrawText(const CSkin &);

	protected:
		const int8*				m_pText;
	};

	//
	// Button
	//
	class CButton : public CGUI::CComponent
	{
	public:
		CButton();
		CButton(const int8 *pText, int x, int y, int w);
		virtual ~CButton() { }

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);

	protected:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseEnter();
		void					OnMouseLeave();

		uint8					m_ButtonStatus;
		const int8*				m_pText;
	};

	//
	// Switch Button
	//
	class CSwitchButton : public CButton
	{
	public:
		CSwitchButton();
		CSwitchButton(const int8 *pText, int x, int y, int w);

		void					SetButtonState(int State) { m_ButtonStatus = State; }

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseEnter();
		void					OnMouseLeave();
	};

	//
	// Arrow Button
	//
	class CArrowButton : public CGUI::CComponent
	{
	public:
		CArrowButton();
		CArrowButton(int x, int y);

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseEnter();
		void					OnMouseLeave();

		uint8					m_ButtonStatus;
	};

	//
	// Level Control
	//
	class CLevelControl : public CGUI::CComponent
	{
	public:
		CLevelControl();
		CLevelControl(const int8 *pText, int x, int y);

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);

		void					SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void					SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16					GetMaxValue()												const	{ return m_MaxValue; }
		int16					GetCurValue()												const	{ return m_CurValue; }

	protected:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);

		int16					m_MaxValue;
		int16					m_CurValue;

		uint8					m_ButtonStatus;
		const int8*				m_pText;
	};

	//
	// Scroll Bar
	//
	class CScrollBar : public CGUI::CComponent
	{
	public:
		CScrollBar();
		virtual ~CScrollBar() { }

		void					SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void					SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16					GetMaxValue()												const	{ return m_MaxValue; }
		int16					GetCurValue()												const	{ return m_CurValue; }

	protected:
		int16					m_MaxValue;
		int16					m_CurValue;
		uint8					m_ButtonStatus;
	};

	//
	// Horizontal Scroll Bar
	//
	class CHScrollBar : public CScrollBar
	{
	public:
		CHScrollBar(int x, int y, int w);

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void					OnMouseEnter();
		void					OnMouseLeave();

		int						GetValueFromPoint(int p);
	};

	//
	// Vertical Scroll Bar
	//
	class CVScrollBar : public CScrollBar
	{
	public:
		CVScrollBar(int x, int y, int h);

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void					OnMouseEnter();
		void					OnMouseLeave();

		int						GetValueFromPoint(int p);
	};

	//
	// List View
	//
	class CListView : public CGUI::CComponent
	{
	public:
		class IItemList
		{
		public:
			virtual int32 Length() pure;
			virtual TVector<CString> CollectItemStrings() pure;
		};

		CListView(int x, int y, int w, int h);

		void					Prepare(const CSkin &);
		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);

		void					Clear();
		void					AddItem(const CString &Item);
		void					RemoveItem(int Index);
		int16					GetNumItems()												const	{ return m_Items.GetLength(); }
		const int16&			GetSelectedItem()											const	{ return m_SelectedItem; }
		void					SetSelectedItem(int);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition);
		void					OnMouseLeave();

		int8					m_ButtonStatus;

		int16					m_SelectedItem;
		int16					m_MaxVisibleItems;

		TVector<CString>		m_Items;
		CVScrollBar*			m_pScroll;
	};
}

#endif