// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_ELEMENT
#define FRAMEWORK_GTK_ELEMENT

#include <framework/base/class.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/smartptr.h>
#include <framework/base/registry.h>
#include <framework/input/inputkit.h>
#include "guievent.h"

namespace NFramework
{
	class CGTK_Skin;
	class CCanvas;
	class CGTK_Element;
	class CGTK_System;
	class CGTK_DragAndDrop;

	typedef TWeakPtr<CGTK_Element> CGTK_ElementWP;
	typedef TSharedPtr<CGTK_Element> CGTK_ElementSP;
	typedef TWeakPtr<CGTK_DragAndDrop> CDragAndDropWP;
	typedef TSharedPtr<CGTK_DragAndDrop> CDragAndDropSP;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_DragAndDrop
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_DragAndDrop : public CClass
	{
		F_CLASS_DECLARE(CGTK_DragAndDrop, CClass);

	public:
		virtual void Draw(CCanvas *, const CGTK_Skin *, const ivec2 &Position) pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_DragAndDrop
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_DragAndDropEvent : public CGTK_Event
	{
	public:
		CGTK_DragAndDropEvent(CGTK_ElementSP Source, CDragAndDropSP DragAndDrop) : CGTK_Event(Source), m_DragAndDrop(DragAndDrop) { }
		CDragAndDropSP m_DragAndDrop;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ElementLook
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ElementLook
	{
	public:
		virtual ~CGTK_ElementLook() { }
		virtual void Draw(CCanvas *, CGTK_Skin *, CGTK_Element *, uint32 Data = 0) pure;
		virtual ivec2 GetSize() const { return ivec2(0, 0); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Element
	// Description: GUI base class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Element : public CClass
	{
		F_CLASS_DECLARE(CGTK_Element, CClass);

		friend class CGTK_System;
		typedef TArray<CGTK_ElementSP> CElementArray;

	public:
		enum EFlag
		{
			FLAG_ALWAYS_ON_TOP		= 0x0001,
			FLAG_ALWAYS_ON_BOTTOM	= 0x0002,
			FLAG_ANCHOR_TOP			= 0x0004,
			FLAG_ANCHOR_LEFT		= 0x0008,
			FLAG_ANCHOR_RIGHT		= 0x0010,
			FLAG_ANCHOR_BOTTOM		= 0x0020,
			FLAG_VISIBLE			= 0x0040,
			FLAG_NO_DRAW			= 0x0080,
			FLAG_NO_DRAW_CHILDREN	= 0x0100,
			FLAG_CLIP				= 0x0200,
			USERFLAGS_BIT			= 16,
		};

	public:
		CGTK_Element();
		virtual ~CGTK_Element();

		virtual void			Initialize()														{ }
		virtual void			SetProperties(const CRegistry &);
		virtual void			Draw();
		virtual void			DrawHierarchy(ivec2 AbsolutePosition = ivec2(0,0));

		virtual void			SetSize(const ivec2 &Size);
		virtual void			SetMargin(const ivec2 &Margin)										{ m_Margin = Margin; }
		virtual void			SetPosition(const ivec2 &Position)									{ m_Position = Position; }
		virtual ivec2			GetSize()													const	{ return m_Size; }
		virtual ivec2			GetMargin()													const	{ return m_Margin; }
		virtual ivec2			GetInnerSize()												const	{ return m_Size - 2*m_Margin; }
		virtual int				GetDrawBuffer()												const	{ return -1; }
		virtual bool			IsPointInside(const ivec2 &p)								const;

		virtual void			OnKeyEvent(const CInputDevice::SEvent &)								{ }
		virtual void 			OnMouseEnter(const CMouse &)										{ }
		virtual void 			OnMouseLeave(const CMouse &)										{ }
		virtual bool			OnMouseClick(const CMouse &, int Button)							{ return false; }
		virtual bool			OnMouseDblClick(const CMouse &, int Button)							{ return false; }
		virtual bool			OnMouseRelease(const CMouse &, int Button)							{ return false; }
		virtual bool 			OnMouseMove(const CMouse &)											{ return false; }
		virtual bool 			OnMouseWheel(const ivec2 &MousePosition, int Delta)					{ return false; }
		virtual bool			OnDragAndDrop(const CDragAndDropSP &)								{ return false; }
		virtual void			OnFlagChanged(int32 Flag, bool bOn);
		virtual void			OnGotFocus();
		virtual void			OnLostFocus();
		virtual void			OnHide();
		virtual void			OnShow();

		virtual void			AddElement(const CGTK_ElementSP &Element, int iTab = -1);
		virtual void			RemoveElement(const CGTK_ElementSP &);
		virtual void			RemoveAllElements();
		virtual bool			IsTopElement() const;

		void					SetId(const CString &Id)											{ m_Id = Id; }
		void					SetLook(CGTK_ElementLook *pLook)									{ m_pLook = pLook; }
		void					SetSizeX(const int x)												{ SetSize(ivec2(x, m_Size.y)); }
		void					SetSizeY(const int y)												{ SetSize(ivec2(m_Size.x, y)); }
		void					SetPositionX(const int x)											{ SetPosition(ivec2(x, m_Position.y)); }
		void					SetPositionY(const int y)											{ SetPosition(ivec2(m_Position.x, y)); }
		void					SetPercentualSize(const ivec2 &s)									{ m_PercentualSize = s; }
		void					SetPercentualPosition(const ivec2 &p)								{ m_PercentualPosition = p; }
		void					SetUserData(int64 UserData)											{ m_UserData = UserData; }
		void					SetGuiSystem(CGTK_System *pGUI);

		void					SetFlag(int32 Flag, bool bOn);
		bool					IsFlagSet(int32 Flag)										const	{ return (m_Flags & Flag) != 0; }

		const CString&			GetId()														const	{ return m_Id; }
		const CGTK_ElementWP&	GetParent()													const	{ return m_Parent; }
		CGTK_ElementLook*		GetLook()															{ return m_pLook; }
		CGTK_System*			GetSystem()															{ return m_pSystem; }
		CElementArray&			GetElements()														{ return m_Elements; }
		int64					GetUserData()														{ return m_UserData; }
		const int64				GetUserData()												const	{ return m_UserData; }

		const ivec2&			GetRelativePosition()										const	{ return m_Position; }
		ivec2					GetAbsolutePosition()										const;
		ivec2					GetAbsolutePosition(const ivec2 &RelativePosition)			const;
		ivec2					GetRelativePosition(const ivec2 &AbsolutePosition)			const;

		bool					IsHot()														const;
		bool					IsVisible()													const;
		bool					HasFocus()													const;

		template <typename T>
		TSharedPtr<T>			FindElement(const CString &Id);

		TSignal1<CGTK_FocusEvent> Signal_OnFocusChanged;
		TSignal1<CGTK_DragAndDropEvent> Signal_OnDragAndDrop;

	private:
		CGTK_ElementSP			GetFocusedElement(const ivec2 &, ivec2 = ivec2(0,0));

	protected:
		uint32					m_Flags;
		int64					m_UserData;

		ivec2					m_Size;
		ivec2					m_Margin;
		ivec2					m_Position;
		ivec2					m_PercentualSize;
		ivec2					m_PercentualPosition;

		CString					m_Id;

		CGTK_ElementWP			m_Parent;
		CElementArray			m_Elements;

		CGTK_Skin*				m_pSkin;
		CGTK_ElementLook*		m_pLook;
		CGTK_System*			m_pSystem;
		CCanvas*				m_pCanvas;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_ElementContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_ElementContainer : public CGTK_Element
	{
		F_CLASS_DECLARE(CGTK_ElementContainer, CGTK_Element);

	public:
		bool IsPointInside(const ivec2 &p) const;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	FindElement
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	TSharedPtr<T> CGTK_Element::FindElement(const CString &Id)
	{
		for (int i = 0; i < m_Elements.GetSize(); i++)
		{
			if (m_Elements[i]->GetId() == Id && CClass::RTC_IsClass<T>(m_Elements[i]))
				return m_Elements[i];

			TSharedPtr<T> Element = m_Elements[i]->FindElement<T>(Id);

			if (Element.IsValidPtr())
				return Element;
		}

		return TSharedPtr<T>();
	}
}

#endif
