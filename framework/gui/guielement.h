// ----------------------------------------------------------------
// File: guielement.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUIELEMENT
#define FRAMEWORK_GUIELEMENT

#include <framework/base/array.h>
#include <framework/base/shared_ptr.h>
#include <framework/base/propertycontainer.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>

namespace NFramework
{
	class CGuiSkin;
	class CGuiSystem;
	class CGuiElement;
	class CGuiRenderAdapter;

	typedef TWeakPtr<CGuiElement> CGuiElementWPtr;
	typedef TSharedPtr<CGuiElement> CGuiElementSPtr;

	// Gui element
	class CGuiElement
	{
		friend class			CGuiSystem;

	public:
		CGuiElement();
		virtual ~CGuiElement();

		virtual void			Initialize(const CGuiSkin &)										{ }
		virtual void			SetProperties(const CPropertyContainer &)							{ }
		virtual void 			Draw(const CGuiSkin &)												{ }
		virtual void 			DrawText(const CGuiSkin &)											{ }

		// Events
		virtual void 			OnMouseDown(const ivec2 &MousePosition, int)						{ }
		virtual void 			OnMouseUp(const ivec2 &MousePosition, int)							{ }
		virtual void 			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)	{ }
		virtual void 			OnMouseEnter()														{ }
		virtual void 			OnMouseLeave()														{ }

		//
		void					AddElement(const CGuiElementSPtr &Element);
		void					RemoveElement(const CGuiElementSPtr &);

		void					PostEvent(int Event, int32 Param = 0);
		CGuiElementSPtr			GetFocusedElement(const ivec2 &MousePositon, ivec2 ScreenPosition = ivec2(0,0));

		void					DrawHierarchy(const CGuiSkin &, ivec2 ScreenPosition = ivec2(0,0));

		void					SetGuiSystem(CGuiSystem *pGUI);

		void					SetID(int ID)														{ m_ID = ID; }
		void					SetVisible(bool Visible)											{ m_Visible = Visible; }
		void					SetPosition(const ivec2 &Position)									{ m_Position = Position; }
		void					SetSize(const ivec2 &Size)											{ m_Size = Size; }

		const ivec2&			GetSize()													const	{ return m_Size; }
		const ivec2&			GetPosition()												const	{ return m_Position; }

		bool					IsHot()														const	{ return m_Hot; }
		bool					IsVisible()													const	{ return m_Visible; }
		bool					IsPointInside(const ivec2 &p)								const;

	protected:
		bool					m_Hot;
		bool					m_Visible;

		int16					m_ID;
		ivec2					m_Position;
		ivec2					m_Margin;
		ivec2					m_Size;
		ubvec3					m_TextColor;

		CGuiSystem*				m_pGuiSystem;
		CGuiRenderAdapter*		m_pRenderAdapter;

		CGuiElementWPtr			m_Parent;
		CGuiElementWPtr			m_WeakThis;
		TArray<CGuiElementSPtr> m_Elements;
	};
}

#endif
