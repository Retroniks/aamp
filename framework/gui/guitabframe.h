// ----------------------------------------------------------------
// File: guitabframe.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TABFRAME
#define FRAMEWORK_GUI_TABFRAME

#include <framework/base/array.h>
#include "guielement.h"

namespace NFramework
{
	class CString;

	namespace NGui
	{
		class CTabButton;

		class CTabFrame : public CElement
		{
			typedef TSharedPtr<CTabButton> CTabButonSPtr;

			RTTI_SINGLE_INHERITANCE(CTabFrame, CElement);

		public:
			CTabFrame() : m_NextTabPosition(0) { }
			~CTabFrame() { }

			void AddTab(const CString &);
			void AddElementToTab(int TabIndex, const CElementSPtr &);
			void SetActiveTab(int TabIndex);
			void SetNextTabPosition(int x) { m_NextTabPosition = x; }

		private:
			void OnClickTabButton(CGuiEvent &);

		private:
			int m_NextTabPosition;

			TArray<CElementSPtr> m_TabFrames;
			TArray<CTabButonSPtr> m_TabButtons;
		};
	}
}

#endif
