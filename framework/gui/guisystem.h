// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SYSTEM
#define FRAMEWORK_GTK_SYSTEM

#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CCanvas;
	class CStepInfo;
	class CRenderDevice;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_System
	// Description: Graphical User Interface
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_System
	{
		friend class CGTK_Element;
		typedef CGTK_System CThisClass;

	public:
		enum EFlag
		{
			FLAG_SHOW_CURSOR		= 0x1,
		};

		CGTK_System();
		~CGTK_System();

		bool						Initialize(CRenderDevice *, CCanvas *, const ivec2 &GuiSize);
		void						Enable();
		void						Disable();
		void						Update(const CStepInfo &);

		void						AddElement(const CGTK_ElementSP &);
		void						RemoveElement(const CGTK_ElementSP &);
		void						LockElement(const CGTK_ElementSP &);
		void						UnlockElement();
		bool						MakeElementOnTop(const CGTK_ElementSP &, CGTK_Element* = 0x0);

		void						SetFlag(int Flag)												{ m_Flags |= Flag; }
		void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

		void						SetSkin(CGTK_Skin *pSkin)										{ m_pSkin = pSkin; }
		void						SetDragAndDrop(const CDragAndDropSP &d, const ivec2 &Off)		{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
		void						SetMouseCursor(const CGTK_SkinPart &Image)						{ m_SkinPart_MouseCursor = Image; }
		void						SetFocusElement(const CGTK_ElementSP &Element);

		const ivec2&				GetMousePosition()												{ return m_MousePosition; }
		const CGTK_ElementWP&		GetHotElement()											const	{ return m_HotElement; }
		const CGTK_ElementWP&		GetFocusElement()										const	{ return m_FocusElement; }
		const CGTK_ElementSP&		GetRoot()												const	{ return m_RootElement; }
		CGTK_Skin*					GetSkin()														{ return m_pSkin; }
		CCanvas*					GetCanvas()														{ return m_pCanvas; }
		bool						IsEnabled()												const	{ return m_bEnabled; }
		bool						IsDragAndDropping()										const	{ return m_DragAndDrop.IsValidPtr(); }

	private:
		void						Draw();
		void						UpdateAllElements();
		void						UpdateLockedElement();
		void						HandleDragAndDrop();
		void						HandleMouseMove(const CGTK_ElementSP &);
		void						HandleMouseDown(const CGTK_ElementSP &, int Button);
		void						HandleMouseUp(const CGTK_ElementSP &, int Button);
		void						HandleMouseWheel(const CGTK_ElementSP &, int Value);
		void						OnResize(CRenderDevice *);

	private:
		int							m_Flags;
		bool						m_bEnabled;
		fp32						m_DblClickTimer;
		fp32						m_DblClickSpeed;

		CGTK_Skin*					m_pSkin;

		// Elements
		CGTK_ElementSP				m_RootElement;
		CGTK_ElementWP				m_LockedElement;
		CGTK_ElementWP				m_HotElement;
		CGTK_ElementWP				m_FocusElement;

		// Drag and drop
		CDragAndDropSP				m_DragAndDrop;
		ivec2						m_DragAndDropDrawOffset;

		// Rendering
		CCanvas*					m_pCanvas;

		// Mouse handling
		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		CGTK_SkinPart				m_SkinPart_MouseCursor;
		CMouse						m_MouseController;
		CKeyboard					m_KeyboardController;
	};
}

#endif
