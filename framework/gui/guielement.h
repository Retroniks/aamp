// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUIELEMENT
#define FRAMEWORK_GUIELEMENT

#include <framework/base/rtc.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/smartptr.h>
#include <framework/base/propertycontainer.h>
#include <framework/input/inputkit.h>
#include "guievent.h"

namespace NFramework
{
	class CCanvas;

	namespace NGui
	{
		class CSkin;
		class CElement;
		class CGuiSystem;
		class CDragAndDrop;

		typedef TWeakPtr<CElement> CElementWP;
		typedef TSharedPtr<CElement> CElementSP;
		typedef TWeakPtr<CDragAndDrop> CDragAndDropWP;
		typedef TSharedPtr<CDragAndDrop> CDragAndDropSP;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CDragAndDrop
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CDragAndDrop : public CRuntimeClass
		{
			F_RTC_DECLARE(CDragAndDrop, CRuntimeClass);

		public:
			virtual void Draw(CCanvas *, const CSkin *, const ivec2 &Position) pure;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CDragAndDrop
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CDragAndDropEvent : public CGuiEvent
		{
		public:
			CDragAndDropEvent(CElementSP Source, CDragAndDropSP DragAndDrop) : CGuiEvent(Source), m_DragAndDrop(DragAndDrop) { }
			CDragAndDropSP m_DragAndDrop;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CElementLook
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CElementLook
		{
		public:
			virtual ~CElementLook() { }
			virtual void Draw(CCanvas *, CSkin *, CElement *, uint32 Data = 0) pure;
			virtual ivec2 GetSize() const { return ivec2(0, 0); }
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CElement
		// Description: GUI base class
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CElement : public CRuntimeClass
		{
			F_RTC_DECLARE(CElement, CRuntimeClass);

			friend class CGuiSystem;
			typedef TArray<CElementSP> CElementArray;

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
				FLAG_SKIP_DRAW			= 0x0080,
				FLAG_CLIP				= 0x0100,
				USERFLAGS_BIT			= 16,
			};

		public:
			CElement();
			virtual ~CElement();

			virtual void			Initialize()														{ }
			virtual void			SetProperties(const CPropertyContainer &);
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

			virtual void			OnKeyEvent(const NInputKit::CController::SEvent &)					{ }
			virtual void 			OnMouseEnter(const NInputKit::CMouseController &)					{ }
			virtual void 			OnMouseLeave(const NInputKit::CMouseController &)					{ }
			virtual bool			OnMouseClick(const NInputKit::CMouseController &, int Button)		{ return false; }
			virtual bool			OnMouseDblClick(const NInputKit::CMouseController &, int Button)	{ return false; }
			virtual bool			OnMouseRelease(const NInputKit::CMouseController &, int Button)		{ return false; }
			virtual bool 			OnMouseMove(const NInputKit::CMouseController &)					{ return false; }
			virtual bool 			OnMouseWheel(const ivec2 &MousePosition, int Delta)					{ return false; }
			virtual bool			OnDragAndDrop(const CDragAndDropSP &)								{ return false; }
			virtual void			OnFlagChanged(int32 Flag, bool bOn);
			virtual void			OnGotFocus();
			virtual void			OnLostFocus();
			virtual void			OnHide();
			virtual void			OnShow();

			virtual void			AddElement(const CElementSP &Element, int iTab = -1);
			virtual void			RemoveElement(const CElementSP &);
			virtual void			RemoveAllElements();
			virtual bool			IsTopElement() const;

			void					SetId(const CString &Id)											{ m_Id = Id; }
			void					SetLook(CElementLook *pLook)										{ m_pLook = pLook; }
			void					SetSizeX(const int x)												{ SetSize(ivec2(x, m_Size.y)); }
			void					SetSizeY(const int y)												{ SetSize(ivec2(m_Size.x, y)); }
			void					SetPositionX(const int x)											{ SetPosition(ivec2(x, m_Position.y)); }
			void					SetPositionY(const int y)											{ SetPosition(ivec2(m_Position.x, y)); }
			void					SetPercentualSize(const ivec2 &s)									{ m_PercentualSize = s; }
			void					SetPercentualPosition(const ivec2 &p)								{ m_PercentualPosition = p; }
			void					SetUserData(int64 UserData)											{ m_UserData = UserData; }
			void					SetGuiSystem(CGuiSystem *pGUI);

			void					SetFlag(int32 Flag, bool bOn);
			bool					IsFlagSet(int32 Flag)										const	{ return (m_Flags & Flag) != 0; }

			const CString&			GetId()														const	{ return m_Id; }
			const CElementWP&		GetParent()													const	{ return m_Parent; }
			CElementLook*			GetLook()															{ return m_pLook; }
			CGuiSystem*				GetSystem()															{ return m_pSystem; }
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

			TSignal1<CFocusEvent>	Signal_OnFocusChanged;
			TSignal1<CDragAndDropEvent> Signal_OnDragAndDrop;

		private:
			CElementSP				GetFocusedElement(const ivec2 &, ivec2 = ivec2(0,0));

		protected:
			int32					m_Flags;
			int64					m_UserData;

			ivec2					m_Size;
			ivec2					m_Margin;
			ivec2					m_Position;
			ivec2					m_PercentualSize;
			ivec2					m_PercentualPosition;

			CString					m_Id;

			CElementWP				m_Parent;
			CElementArray			m_Elements;

			CSkin*					m_pSkin;
			CElementLook*			m_pLook;
			CGuiSystem*				m_pSystem;
			CCanvas*				m_pCanvas;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CElementContainer
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CElementContainer : public CElement
		{
			F_RTC_DECLARE(CElementContainer, CElement);

		public:
			bool IsPointInside(const ivec2 &p) const;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	FindElement
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		template <typename T>
		TSharedPtr<T> CElement::FindElement(const CString &Id)
		{
			for (int i = 0; i < m_Elements.GetSize(); i++)
			{
				if (m_Elements[i]->GetId() == Id && RTC_IsClass<T>(m_Elements[i]))
					return m_Elements[i];

				TSharedPtr<T> Element = m_Elements[i]->FindElement<T>(Id);

				if (Element.IsValidPtr())
					return Element;
			}

			return TSharedPtr<T>();
		}
	}
}

#endif
