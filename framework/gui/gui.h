// ----------------------------------------------------------------
// File: gui.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI
#define FRAMEWORK_GUI

#include <framework/func/string.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include "skin.h"

namespace NFramework
{
	//
	// Event Callback Target
	//
	class CEventCallback
	{
	public:
		virtual void OnGotEvent(int From, int Event, int32 Param) pure;
	};

	//
	// Widget
	//
	class CComponent
	{
		friend class		CGUI;

	public:
		CComponent() : m_Visible(true), m_Hot(false), m_ID(-1), m_pComponent(0x0) { }
		virtual ~CComponent()	{ }

		virtual void			Prepare()															{ }
		virtual void 			Draw(const CSkin &) pure;
		virtual void 			DrawText(const CSkin &)												{ }

		// Events
		virtual void 			OnMouseDown(const ivec2 &, int)										{ }
		virtual void 			OnMouseUp(const ivec2 &, int)										{ }
		virtual void 			OnMouseMove(const ivec2 &)											{ }
		virtual void 			OnMouseEnter()														{ }
		virtual void 			OnMouseLeave()														{ }

		//
		void					AddComponent(CComponent *pComponent)								{ m_SubComponenets.InsertLast(pComponent); }

		void					SetID(int ID)														{ m_ID = ID; }
		void					SetGUI(CGUI *pGUI)													{ m_pGUI = pGUI; }
		void					SetVisible(bool Visible)											{ m_Visible = Visible; }
		void					SetPosition(const ivec2 &Position)									{ m_Position = Position; }
		void					SetTextColor(const ubvec3 &Color)									{ m_TextColor = Color; }

		CSkinComponent*			GetSkinComponent()													{ return m_pComponent; }

		bool					IsHot()														const	{ return m_Hot; }
		bool					IsVisible()													const	{ return m_Visible; }
		bool					IsPointInside(const ivec2 &p)								const;

	protected:
		void					DrawSubComponents(const CSkin &);
		void					PostEvent(int Event, int32 Param);

		CGUI*					m_pGUI;
		CSkinComponent*			m_pComponent;

		int16					m_ID;
		ivec2					m_Position;
		ivec2					m_Size;
		ubvec3					m_TextColor;

		TVector<CComponent*>	m_SubComponenets;

		bool					m_Hot;
		bool					m_Visible;
	};

	//
	// Button
	//
	class CButton : public CComponent
	{
	public:
		CButton();
		CButton(const int8 *pText, int x, int y, int w);
		virtual ~CButton() { }

		void					Prepare();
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
	class CArrowButton : public CComponent
	{
	public:
		CArrowButton();
		CArrowButton(int x, int y);

		void					Prepare();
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
	class CLevelControl : public CComponent
	{
	public:
		CLevelControl();
		CLevelControl(const int8 *pText, int x, int y);

		void					Prepare();
		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);

		void					SetMaxValue(int16 MaxValue)											{ m_MaxValue = Max(MaxValue, 1); }
		void					SetCurValue(int16 CurValue)											{ m_CurValue = CurValue; }

		int16					GetMaxValue()												const	{ return m_MaxValue; }
		int16					GetCurValue()												const	{ return m_CurValue; }

	protected:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &);

		int16					m_MaxValue;
		int16					m_CurValue;

		uint8					m_ButtonStatus;
		const int8*				m_pText;
	};

	//
	// Scroll Bar
	//
	class CScrollBar : public CComponent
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

		void					Prepare();
		void					Draw(const CSkin &);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &);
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

		void					Prepare();
		void					Draw(const CSkin &);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &);
		void					OnMouseEnter();
		void					OnMouseLeave();

		int						GetValueFromPoint(int p);
	};

	//
	// List View
	//
	class CListView : public CComponent
	{
	public:
		class IItemList
		{
		public:
			virtual int32 Length() pure;
			virtual TVector<CString> CollectItemStrings() pure;
		};

		CListView(int x, int y, int w, int h);

		void					Draw(const CSkin &);
		void					DrawText(const CSkin &);
		void					Prepare();

		void					Clear();
		void					AddItem(const CString &Item);
		void					RemoveItem(int Index);
		int16					GetNumItems()												const	{ return m_Items.GetLength(); }
		const int16&			GetSelectedItem()											const	{ return m_SelectedItem; }
		void					SetSelectedItem(int);

	private:
		void					OnMouseDown(const ivec2 &, int);
		void					OnMouseUp(const ivec2 &, int);
		void					OnMouseMove(const ivec2 &);
		void					OnMouseLeave();

		int8					m_ButtonStatus;

		int16					m_SelectedItem;
		int16					m_MaxVisibleItems;

		TVector<CString>		m_Items;
		CVScrollBar*			m_pScroll;
	};

	//
	// GUI
	//
	class CGUI
	{
	public:
		enum
		{
			EFlag_LockMouseX	= 1,
			EFlag_LockMouseY	= 2,

			EEvent_MouseClick	= 0,
			EEvent_Change
		};

		CGUI();
		~CGUI();

		bool					Initialize(CSkin &);

		void					Draw();
		void					Update();

		void					AddComponenet(CComponent *);
		void					LockComponent(CComponent *);

		CButton*				AddButton(const int8 *pText, int x, int y, int w);
		CSwitchButton*			AddSwitchButton(const int8 *pText, int x, int y, int w);
		CArrowButton*			AddArrowButton(int x, int y);
		CListView*				AddListView(int x, int y, int w, int h);
		CVScrollBar*			AddVScrollBar(int x, int y, int h);
		CHScrollBar*			AddHScrollBar(int x, int y, int w);

		void					RaiseFlag(int Flag)													{ m_Flags |= Flag; }
		void					ClearFlag(int Flag)													{ m_Flags &= ~Flag; }
		void					SetEventCallback(CEventCallback *pCallback)							{ m_pEventCallback = pCallback; }
		CSkin*					GetSkin()															{ return m_pSkin; }

		CEventCallback*			m_pEventCallback;

	private:
		void					UpdateComponent(CComponent *);
		void					UpdateLockedComponent();

		uint8					m_Flags;

		CSkin*					m_pSkin;
		CSkinComponent*			m_pMouseCursor;
		CComponent*				m_pLockedComponent;

		ivec2					m_MousePosition;
		ivec2					m_OldMousePosition;
		TVector<CComponent*>	m_Components;
	};
}

#endif
