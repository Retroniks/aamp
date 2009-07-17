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
	class CRenderDevice;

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

			bool						Initialize(CRenderDevice *, CRenderAdapter *, CSkin *, const ivec2 &GuiSize);
			void						Enable();
			void						Disable();
			void						Update(const CStepInfo &);

			void						AddElement(const CElementSP &);
			void						RemoveElement(const CElementSP &);
			void						LockElement(const CElementSP &);
			void						UnlockElement();
			bool						MakeElementOnTop(const CElementSP &, CElement* = 0x0);

			void						SetFlag(int Flag)												{ m_Flags |= Flag; }
			void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

			void						SetDragAndDrop(const CDragAndDropSP &d, const ivec2 &Off)	{ m_DragAndDrop = d; m_DragAndDropDrawOffset = Off; }
			void						SetMouseCursorImage(const CSkin::CImage &Image)				{ m_MouseCursorImage = Image; }
			void						SetFocusElement(const CElementSP &Element);

			const ivec2&				GetMousePosition()												{ return m_MousePosition; }
			const CElementWP&			GetHotElement()											const	{ return m_HotElement; }
			const CElementWP&			GetFocusElement()										const	{ return m_FocusElement; }
			const CElementSP&			GetRoot()										const	{ return m_RootElement; }
			CSkin*						GetSkin()														{ return m_pSkin; }
			CRenderAdapter*				GetRenderAdapter()												{ return m_pRenderAdapter; }
			bool						IsEnabled()												const	{ return m_bEnabled; }
			bool						IsDragAndDropping()										const	{ return m_DragAndDrop.IsValidPtr(); }

		private:
			void						Draw();
			void						UpdateAllElements();
			void						UpdateLockedElement();
			void						HandleDragAndDrop();
			void						HandleMouseMove(const CElementSP &);
			void						HandleMouseDown(const CElementSP &, int Button);
			void						HandleMouseUp(const CElementSP &, int Button);
			void						HandleMouseWheel(const CElementSP &, int Value);
			void						OnResize(CRenderDevice *);

		private:
			int							m_Flags;
			bool						m_bEnabled;
			fp32						m_DblClickTimer;
			fp32						m_DblClickSpeed;

			CSkin*						m_pSkin;

			// Elements
			CElementSP					m_RootElement;
			CElementWP					m_LockedElement;
			CElementWP					m_HotElement;
			CElementWP					m_FocusElement;

			// Drag and drop
			CDragAndDropSP				m_DragAndDrop;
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
