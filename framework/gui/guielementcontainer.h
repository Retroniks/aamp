// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guielementcontainer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_ELEMENTCONTAINER
#define FRAMEWORK_GUI_ELEMENTCONTAINER

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	class CString;

	namespace NGui
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CElementContainer
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CElementContainer : public CElement
		{
			F_RTC_DECLARE(CElementContainer, CElement);

		public:
			bool IsPointInside(const ivec2 &p) const;
		};
	} 
}

#endif
