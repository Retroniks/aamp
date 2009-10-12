// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiimagebox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_IMAGEBOX
#define FRAMEWORK_GUI_IMAGEBOX

#include <framework/base/registry.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CImageBox
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CImageBox : public CElement
		{
			F_CLASS_DECLARE(CImageBox, CElement);

		public:
			void			Initialize();
			void			SetImage(const CTextureSP &Image) { m_Texture = Image; }
			void			SetProperties(const CRegistry &);
			void			Draw();

		private:
			CTextureSP		m_Texture;
		};
	} 
}

#endif
