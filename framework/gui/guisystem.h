// ----------------------------------------------------------------
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUISYSTEM
#define FRAMEWORK_GUISYSTEM

#include <framework/base/propertycontainer.h>
#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guielement.h"
#include "guiskin.h"

namespace NFramework
{
	class CGuiSystem;
	class CGuiRootElement;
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

		enum EEvent
		{
			EVENT_MOUSE_CLICK	= 0,
			EVENT_MOUSE_ENTER,
			EVENT_MOUSE_LEAVE,
			EVENT_CHANGE,
			EVENT_CREATE,
			EVENT_DESTROY
		};

		// Event Callback Target
		class CEventCallback
		{
		public:
			virtual void OnEvent(int From, int Event, int32 Param) pure;
		};

		CGuiSystem();
		~CGuiSystem();

		bool						Initialize(CGuiSkin &, CGuiRenderAdapter &);
		void						Finalize();
		void						Enable();
		void						Disable();
		void						Update(float dt);

		void						AddElement(const CGuiElementSPtr &);
		void						RemoveElement(const CGuiElementSPtr &);
		void						LockElement(const CGuiElementSPtr &);
		void						UnlockElement();

		void						SetFlag(int Flag)												{ m_Flags |= Flag; }
		void						ClearFlag(int Flag)												{ m_Flags &= ~Flag; }

		void						SetEventCallback(CEventCallback *pCallback)						{ m_pEventCallback = pCallback; }
		void						SetMouseCursorImage(const CGuiSkin::CImage &Image)				{ m_MouseCursorImage = Image; }
		const ivec2&				GetMousePosition()												{ return m_MousePosition; }
		const CGuiElementWPtr&		GetFocusedElement()										const	{ return m_FocusedElement; }
		CGuiSkin*					GetSkin()														{ return m_pSkin; }
		bool						IsEnabled()												const	{ return m_Enabled; }

		void						SpawnDialog(const CPropertyContainer &, CGuiElement *pRootElement);

	private:
		void						Draw();
		bool						UpdateElement(const CGuiElementSPtr &);
		void						UpdateLockedElement();

	private:
		int							m_Flags;
		bool						m_Enabled;

		CGuiSkin*					m_pSkin;
		CEventCallback*				m_pEventCallback;

		// Elements
		CGuiElementSPtr				m_RootElement;
		CGuiElementWPtr				m_LockedElement;
		CGuiElementWPtr				m_FocusedElement;

		// Rendering
		CGuiRenderAdapter*			m_pRenderAdapter;

		// Mouse handling
		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		CGuiSkin::CImage			m_MouseCursorImage;
		NInputKit::CMouseController	m_MouseController;
	};
}

#endif
