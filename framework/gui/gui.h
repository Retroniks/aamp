// ----------------------------------------------------------------
// File: gui.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI
#define FRAMEWORK_GUI

#include <framework/base/string.h>
#include <framework/math/vector2.h>
#include <framework/math/vector3.h>
#include <framework/input/inputkit.h>
#include "skin.h"

namespace NFramework
{

	//
	// OpenGL Graphical User Interface
	//
	class CGUI
	{
	public:
		enum
		{
			FLAG_LOCK_MOUSE_X	= 0x1,
			FLAG_LOCK_MOUSE_Y	= 0x2,
			FLAG_SHOW_CURSOR	= 0x4,

			EVENT_MOUSE_CLICK	= 0,
			EVENT_MOUSE_ENTER,
			EVENT_MOUSE_LEAVE,
			EVENT_CHANGE,
			EVENT_CREATE,
			EVENT_DESTROY
		};

		//
		// Event Callback Target
		//
		class CEventCallback
		{
		public:
			virtual void OnEvent(int From, int Event, int32 Param) pure;
		};

		//
		// Component
		//
		class CComponent
		{
			friend class			CGUI;

		public:
			CComponent();
			virtual ~CComponent();

			virtual void			Prepare(const CSkin &)												{ }
			virtual void 			Draw(const CSkin &)													{ }
			virtual void 			DrawText(const CSkin &)												{ }

			// Events
			virtual void 			OnMouseDown(const ivec2 &MousePosition, int)						{ }
			virtual void 			OnMouseUp(const ivec2 &MousePosition, int)							{ }
			virtual void 			OnMouseMove(const ivec2 &MouseDelta, const ivec2 &MousePosition)	{ }
			virtual void 			OnMouseEnter()														{ }
			virtual void 			OnMouseLeave()														{ }

			//
			void					AddComponent(CComponent *pComponent);
			void					PostEvent(int Event, int32 Param = 0);
			CComponent*				GetFocusedComponent(const ivec2 &MousePositon, ivec2 ScreenPosition = ivec2(0,0));

			void					DrawHierarchy(const CSkin &, ivec2 ScreenPosition = ivec2(0,0));
			void					DrawTextHierarchy(const CSkin &, ivec2 ScreenPosition = ivec2(0,0));

			void					SetID(int ID)														{ m_ID = ID; }
			void					SetOwner(CGUI *pGUI)													{ m_pGUI = pGUI; }
			void					SetVisible(bool Visible)											{ m_Visible = Visible; }
			void					SetPosition(const ivec2 &Position)									{ m_Position = Position; }
			void					SetTextColor(const ubvec3 &Color)									{ m_TextColor = Color; }

			bool					IsHot()														const	{ return m_Hot; }
			bool					IsVisible()													const	{ return m_Visible; }
			bool					IsPointInside(const ivec2 &p)								const;

			CSkinComponent*			GetSkinComponent()													{ return m_pComponent; }

		protected:
			CGUI*					m_pGUI;
			CSkinComponent*			m_pComponent;

			bool					m_Hot;
			bool					m_Visible;

			int16					m_ID;
			ivec2					m_Position;
			ivec2					m_Size;
			ubvec3					m_TextColor;

			CComponent*				m_pParent;
			TVector<CComponent*>	m_ChildComponenets;
		};

		class CRoot : public CComponent
		{
		public:
			
		};

		CGUI();
		~CGUI();

		bool						Initialize(CSkin &);
		void						Finalize();
		void						Enable();
		void						Disable();
		void						Update();
		void						Draw();

		void						AddComponenet(CComponent *);
		void						LockComponent(CComponent *);

		void						SpawnMessageBox(const char *pText, const char *pCaption);

		void						SetFlag(int Flag, bool On);
		void						SetEventCallback(CEventCallback *pCallback)							{ m_pEventCallback = pCallback; }
		const ivec2&				GetMousePosition()													{ return m_MousePosition; }
		CSkin*						GetSkin()															{ return m_pSkin; }

		const CComponent*			GetFocusedComponent()										const	{ return m_pFocusedComponent; }

	private:
		bool						UpdateComponent(CComponent *);
		void						UpdateLockedComponent();

		uint8						m_Flags;
		bool						m_Enabled;

		CSkin*						m_pSkin;
		CSkinComponent*				m_pMouseCursor;
		CComponent*					m_pLockedComponent;
		CComponent*					m_pFocusedComponent;
		CEventCallback*				m_pEventCallback;

		ivec2						m_MouseDelta;
		ivec2						m_MousePosition;
		TVector<CComponent*>		m_Components;

		NInputKit::CMouseController	m_Mouse;
	};
}

#endif
