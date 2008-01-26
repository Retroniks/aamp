// ----------------------------------------------------------------
// File: gui.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI
#define FRAMEWORK_GUI

#include <framework/base/string.h>
#include <framework/base/shared_ptr.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/input/inputkit.h>
#include "skin.h"

namespace NFramework
{

	// Graphical User Interface
	class CGui
	{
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

		class CComponent;

		typedef TWeakPtr<CComponent> CWeakComponentPtr;
		typedef TSharedPtr<CComponent> CSharedComponentPtr;

		// Event Callback Target
		class CEventCallback
		{
		public:
			virtual void OnEvent(int From, int Event, int32 Param) pure;
		};

		// Component
		class CComponent
		{
			friend class			CGui;

		public:
			CComponent();
			virtual ~CComponent();

			virtual void			Initialize(const CSkin &)												{ }
			virtual void 			Draw(const CSkin &)													{ }
			virtual void 			DrawText(const CSkin &)												{ }

			// Events
			virtual void 			OnMouseDown(const ivec2 &MousePosition, int)						{ }
			virtual void 			OnMouseUp(const ivec2 &MousePosition, int)							{ }
			virtual void 			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)	{ }
			virtual void 			OnMouseEnter()														{ }
			virtual void 			OnMouseLeave()														{ }

			//
			void					AddComponent(const CSharedComponentPtr &Component);
			void					PostEvent(int Event, int32 Param = 0);
			CSharedComponentPtr		GetFocusedComponent(const ivec2 &MousePositon, ivec2 ScreenPosition = ivec2(0,0));

			void					DrawHierarchy(const CSkin &, ivec2 ScreenPosition = ivec2(0,0));
			void					DrawTextHierarchy(const CSkin &, ivec2 ScreenPosition = ivec2(0,0));

			void					SetID(int ID)														{ m_ID = ID; }
			void					SetOwner(CGui *pGUI)												{ m_pGUI = pGUI; }
			void					SetVisible(bool Visible)											{ m_Visible = Visible; }
			void					SetPosition(const ivec2 &Position)									{ m_Position = Position; }
			void					SetTextColor(const ubvec3 &Color)									{ m_TextColor = Color; }

			bool					IsHot()														const	{ return m_Hot; }
			bool					IsVisible()													const	{ return m_Visible; }
			bool					IsPointInside(const ivec2 &p)								const;

			CSkinComponent*			GetSkinComponent()													{ return m_pComponent; }

		protected:
			CGui*					m_pGUI;
			CSkinComponent*			m_pComponent;

			bool					m_Hot;
			bool					m_Visible;

			int16					m_ID;
			ivec2					m_Position;
			ivec2					m_Size;
			ubvec3					m_TextColor;

			CWeakComponentPtr		m_Parent;
			CWeakComponentPtr		m_WeakThis;
			TVector<CSharedComponentPtr> m_ChildComponenets;
		};

		class CRoot : public CComponent
		{
		public:
			
		};

		CGui();
		~CGui();

		bool						Initialize(CSkin &);
		void						Finalize();
		void						Enable();
		void						Disable();
		void						Update();
		void						Draw();

		void						AddComponenet(const CSharedComponentPtr &);
		void						LockComponent(const CSharedComponentPtr &);
		void						UnlockComponent();

		void						SpawnMessageBox(const char *pText, const char *pCaption);

		void						SetFlag(int Flag, bool On);
		void						SetEventCallback(CEventCallback *pCallback)							{ m_pEventCallback = pCallback; }
		const ivec2&				GetMousePosition()													{ return m_MousePosition; }
		CSkin*						GetSkin()															{ return m_pSkin; }

		const CWeakComponentPtr&	GetFocusedComponent()										const	{ return m_FocusedComponent; }

	private:
		bool						UpdateComponent(const CSharedComponentPtr &);
		void						UpdateLockedComponent();

		uint8						m_Flags;
		bool						m_Enabled;

		CSkin*						m_pSkin;
		CSkinComponent*				m_pMouseCursor;
		CWeakComponentPtr			m_LockedComponent;
		CWeakComponentPtr			m_FocusedComponent;
		CEventCallback*				m_pEventCallback;

		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		TVector<CSharedComponentPtr> m_Components;

		NInputKit::CMouseController	m_Mouse;
	};
}

#endif
