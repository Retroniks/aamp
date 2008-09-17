// ----------------------------------------------------------------
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUISYSTEM
#define FRAMEWORK_GUISYSTEM

#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guidraganddrop.h"
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CGuiSystem;
	class CGuiRenderAdapter;

	// Graphical User Interface
	class CGuiSystem
	{
		friend class CGuiElement;

	public:
		enum EFlag
		{
			FLAG_SHOW_CURSOR	= 0x1,
		};

		CGuiSystem();
		~CGuiSystem();

		bool						Initialize(CGuiSkin *, CGuiRenderAdapter *, const ivec2 &GuiSize);
		void						Enable();
		void						Disable();
		void						Update(float dt);

		void						AddElement(const CGuiElementSPtr &);
		void						RemoveElement(const CGuiElementSPtr &);
		void						LockElement(const CGuiElementSPtr &);
		void						UnlockElement();
		bool						MakeElementOnTop(const CGuiElementSPtr &, CGuiElement* = 0x0);

		void						SetFlag(int Flag)												{ m_Flags |= Flag; }
		void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

		void						SetDragAndDrop(const CGuiDragAndDropSPtr &d, const ivec2 &Off)	{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
		void						SetMouseCursorImage(const CGuiSkin::CImage &Image)				{ m_MouseCursorImage = Image; }
		void						SetFocusElement(const CGuiElementSPtr &Element);

		const ivec2&				GetMousePosition()												{ return m_MousePosition; }
		const CGuiElementWPtr&		GetHotElement()											const	{ return m_HotElement; }
		const CGuiElementWPtr&		GetFocusElement()										const	{ return m_FocusElement; }
		const CGuiElementSPtr&		GetRootElement()										const	{ return m_RootElement; }
		CGuiSkin*					GetSkin()														{ return m_pSkin; }
		bool						IsEnabled()												const	{ return m_Enabled; }
		bool						IsDragAndDropping()										const	{ return m_DragAndDrop; }

	private:
		void						Draw();
		void						UpdateAllElements();
		void						UpdateLockedElement();
		void						HandleDragAndDrop();
		void						HandleMouseMove(const CGuiElementSPtr &);
		void						HandleMouseDown(const CGuiElementSPtr &, int Button);
		void						HandleMouseUp(const CGuiElementSPtr &, int Button);
		void						HandleMouseWheel(const CGuiElementSPtr &, int Value);

	private:
		int							m_Flags;
		bool						m_Enabled;

		CGuiSkin*					m_pSkin;

		// Elements
		CGuiElementSPtr				m_RootElement;
		CGuiElementWPtr				m_LockedElement;
		CGuiElementWPtr				m_HotElement;
		CGuiElementWPtr				m_FocusElement;

		// Drag and drop
		CGuiDragAndDropSPtr			m_DragAndDrop;
		ivec2						m_DragAndDropDrawOffset;

		// Rendering
		CGuiRenderAdapter*			m_pRenderAdapter;

		// Mouse handling
		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		CGuiSkin::CImage			m_MouseCursorImage;
		NInputKit::CMouseController	m_MouseController;
		NInputKit::CKeyboardController m_KeyboardController;
	};
}

#endif
