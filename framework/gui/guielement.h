// ----------------------------------------------------------------
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIELEMENT
#define FRAMEWORK_GUIELEMENT

#include <framework/base/rtti.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/base/array.h>
#include <framework/base/signal.h>
#include <framework/base/shared_ptr.h>
#include <framework/base/propertycontainer.h>
#include <framework/input/inputkit.h>
#include "guievent.h"

namespace NFramework
{
	class CGuiSkin;
	class CGuiSystem;
	class CGuiElement;
	class CGuiDragAndDrop;
	class CGuiRenderAdapter;

	typedef TWeakPtr<CGuiElement> CGuiElementWPtr;
	typedef TSharedPtr<CGuiElement> CGuiElementSPtr;
	typedef TSharedPtr<CGuiDragAndDrop> CGuiDragAndDropSPtr;

	// Element Type
	class CGuiElementType
	{
	public:
		virtual void			Initialize(const CGuiSkin *);
	
	private:
	};

	// Element
	class CGuiElement : public CRtti
	{
		friend class CGuiSystem;
		typedef TArray<CGuiElementSPtr> CGuiElementArray;

	public:
		enum EFlag
		{
			FLAG_AUTO_RESIZE			= 0x1,
			FLAG_ALWAYS_ON_TOP			= 0x2,
			FLAG_ALWAYS_ON_BOTTOM		= 0x4
		};

	public:
		CGuiElement();
		virtual ~CGuiElement();

		virtual void			Initialize()														{ }
		virtual void			SetProperties(const CPropertyContainer &);
		virtual void			Draw()																{ }
		virtual void			DrawHierarchy(ivec2 AbsolutePosition = ivec2(0,0));

		virtual void			SetSize(const ivec2 &Size);
		virtual void			SetPosition(const ivec2 &Position)									{ m_Position = Position; }
		virtual bool			IsPointInside(const ivec2 &p)								const;
		virtual int				GetDrawBuffer()												const	{ return -1; }

		virtual void			OnKeyEvent(const NInputKit::CController::SEvent &)					{ }
		virtual void 			OnMouseEnter(const NInputKit::CMouseController &)					{ }
		virtual void 			OnMouseLeave(const NInputKit::CMouseController &)					{ }
		virtual bool 			OnMouseDown(const ivec2 &MousePosition, int Button)					{ return false; }
		virtual bool 			OnMouseUp(const ivec2 &MousePosition, int Button)					{ return false; }
		virtual bool 			OnMouseMove(const NInputKit::CMouseController &)					{ return true;  }
		virtual bool 			OnMouseWheel(const ivec2 &MousePosition, int Delta)					{ return false; }
		virtual bool			OnDragAndDrop(const CGuiDragAndDropSPtr &)							{ return false; }
		virtual void			OnGotFocus();
		virtual void			OnLostFocus();

		void					AddElement(const CGuiElementSPtr &Element);
		void					RemoveElement(const CGuiElementSPtr &);
		void					RemoveAllElements();
		bool					IsTopElement() const;

		void					SetId(const CString &Id)											{ m_Id = Id; }
		void					SetVisible(bool Visible)											{ m_Visible = Visible; }
		void					SetGuiSystem(CGuiSystem *pGUI);

		void					SetFlag(EFlag Flag)													{ m_Flags |= Flag; }
		void					ClearFlag(EFlag Flag)												{ m_Flags &= ~Flag; }
		bool					CheckFlag(EFlag Flag)										const	{ return (m_Flags & Flag) > 0; }

		const CString&			GetId()														const	{ return m_Id; }
		const ivec2&			GetSize()													const	{ return m_Size; }
		const CGuiElementWPtr&	GetParent()													const	{ return m_Parent; }
		CGuiSystem*				GetSystem()															{ return m_pSystem; }
		CGuiElementArray&		GetElements() { return m_Elements; }

		const ivec2&			GetRelativePosition()										const	{ return m_Position; }
		ivec2					GetAbsolutePosition()										const;
		ivec2					GetAbsolutePosition(const ivec2 &RelativePosition)			const;
		ivec2					GetRelativePosition(const ivec2 &AbsolutePosition)			const;

		bool					IsHot()														const	{ return m_Hot; }
		bool					IsVisible()													const	{ return m_Visible; }

		template <typename T>
		TSharedPtr<T>			FindElement(const CString &Id);

	public:
		TSignal1<CFocusEvent&>	FocusChangedSignal;

	protected:
		CGuiElementSPtr			GetFocusedElement(const ivec2 &, ivec2 = ivec2(0,0));

	protected:
		bool					m_Hot;
		bool					m_Visible;

		int						m_Flags;

		ivec2					m_Position;
		ivec2					m_Margin;
		ivec2					m_Size;

		CString					m_Id;

		CGuiElementWPtr			m_Parent;
		CGuiElementWPtr			m_WeakThis;
		CGuiElementArray		m_Elements;

		CGuiSkin*				m_pSkin;
		CGuiSystem*				m_pSystem;
		CGuiRenderAdapter*		m_pRenderAdapter;
	};

	// ----------------------------------------------------------------
	// Name:		FindElement
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	TSharedPtr<T> NFramework::CGuiElement::FindElement(const CString &Id)
	{
		for (int i = 0; i < m_Elements.GetSize(); i++)
		{
			if (m_Elements[i]->GetId() == Id && RttiIsType<T>(m_Elements[i].Get()))
				return m_Elements[i].StaticCast<T>();

			TSharedPtr<T> Element = m_Elements[i]->FindElement<T>(Id);

			if (Element)
				return Element;
		}

		return TSharedPtr<T>();
	}
}

#endif
