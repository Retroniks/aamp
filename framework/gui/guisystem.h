// ----------------------------------------------------------------
// File: guisystem.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUISYSTEM
#define FRAMEWORK_GUISYSTEM

#include <framework/math/vec2.h>
#include <framework/input/inputkit.h>
#include "guielement.h"
#include "skin.h"

namespace NFramework
{
	class CGuiSystem;
	class CGuiRenderAdapterBase;

	// Graphical User Interface
	class CGuiSystem
	{
		friend class CGuiElement;

	public:
		enum EFlag
		{
			FLAG_LOCK_MOUSE_X	= 0x1,
			FLAG_LOCK_MOUSE_Y	= 0x2,
			FLAG_SHOW_CURSOR	= 0x4,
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

		bool						Initialize(CGuiSkin &, CGuiRenderAdapterBase &);
		void						Finalize();
		void						Enable();
		void						Disable();
		void						Update();
		void						Draw();

		void						AddElement(const CGuiElementSPtr &);
		void						LockElement(const CGuiElementSPtr &);
		void						UnlockElement();

		void						SpawnMessageBox(const char *pText, const char *pCaption);

		void						SetFlag(int Flag, bool On);
		void						SetEventCallback(CEventCallback *pCallback)							{ m_pEventCallback = pCallback; }
		const ivec2&				GetMousePosition()													{ return m_MousePosition; }
		CGuiSkin*						GetSkin()															{ return m_pSkin; }

		const CGuiElementWPtr&		GetFocusedElement()										const	{ return m_FocusedElement; }

	private:
		bool						UpdateElement(const CGuiElementSPtr &);
		void						UpdateLockedElement();

		uint8						m_Flags;
		bool						m_Enabled;

		CGuiSkin*						m_pSkin;
		CGuiElementWPtr				m_LockedElement;
		CGuiElementWPtr				m_FocusedElement;
		CEventCallback*				m_pEventCallback;

		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		TArray<CGuiElementSPtr>		m_Elements;

		CGuiRenderAdapterBase*		m_pRenderAdapter;

		NInputKit::CMouseController	m_Mouse;
	};
}

#endif
