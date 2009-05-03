// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUISYSTEM
#define FRAMEWORK_GUISYSTEM

#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guidraganddrop.h"
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CStepInfo;

	namespace NGui
	{
		class CGuiSystem;
		class CRenderAdapter;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CGuiSystem
		// Description: Graphical User Interface
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CGuiSystem
		{
			friend class CElement;
			typedef CGuiSystem CThisClass;

		public:
			enum EFlag
			{
				FLAG_SHOW_CURSOR		= 0x1,
			};

			CGuiSystem();
			~CGuiSystem();

			bool						Initialize(CSkin *, CRenderAdapter *, const ivec2 &GuiSize);
			void						Enable();
			void						Disable();
			void						Update(const CStepInfo &);

			void						AddElement(const CElementSPtr &);
			void						RemoveElement(const CElementSPtr &);
			void						LockElement(const CElementSPtr &);
			void						UnlockElement();
			bool						MakeElementOnTop(const CElementSPtr &, CElement* = 0x0);

			void						SetFlag(int Flag)												{ m_Flags |= Flag; }
			void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

			void						SetDragAndDrop(const CDragAndDropSPtr &d, const ivec2 &Off)	{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
			void						SetMouseCursorImage(const CSkin::CImage &Image)				{ m_MouseCursorImage = Image; }
			void						SetFocusElement(const CElementSPtr &Element);

			const ivec2&				GetMousePosition()												{ return m_MousePosition; }
			const CElementWPtr&			GetHotElement()											const	{ return m_HotElement; }
			const CElementWPtr&			GetFocusElement()										const	{ return m_FocusElement; }
			const CElementSPtr&			GetRootElement()										const	{ return m_RootElement; }
			CSkin*						GetSkin()														{ return m_pSkin; }
			CRenderAdapter*				GetRenderAdapter()												{ return m_pRenderAdapter; }
			bool						IsEnabled()												const	{ return m_bEnabled; }
			bool						IsDragAndDropping()										const	{ return m_DragAndDrop.IsValidPtr(); }

		private:
			void						Draw();
			void						UpdateAllElements();
			void						UpdateLockedElement();
			void						HandleDragAndDrop();
			void						HandleMouseMove(const CElementSPtr &);
			void						HandleMouseDown(const CElementSPtr &, int Button);
			void						HandleMouseUp(const CElementSPtr &, int Button);
			void						HandleMouseWheel(const CElementSPtr &, int Value);
			void						OnResize(NGraphicsKit::CDisplayContext &);

		private:
			int							m_Flags;
			bool						m_bEnabled;
			fp32						m_DblClickTimer;
			fp32						m_DblClickSpeed;

			CSkin*						m_pSkin;

			// Elements
			CElementSPtr				m_RootElement;
			CElementWPtr				m_LockedElement;
			CElementWPtr				m_HotElement;
			CElementWPtr				m_FocusElement;

			// Drag and drop
			CDragAndDropSPtr			m_DragAndDrop;
			ivec2						m_DragAndDropDrawOffset;

			// Rendering
			CRenderAdapter*				m_pRenderAdapter;

			// Mouse handling
			ivec2						m_MouseDelta;
			ivec2						m_MousePosition;
			CSkin::CImage				m_MouseCursorImage;
			NInputKit::CMouseController	m_MouseController;
			NInputKit::CKeyboardController m_KeyboardController;
		};
	}
}

#endif
