// ----------------------------------------------------------------
// File: guiimagebox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_IMAGEBOX
#define FRAMEWORK_GUI_IMAGEBOX

#include <framework/base/propertycontainer.h>
#include "guisystem.h"

namespace NFramework
{
	namespace NGui
	{
		//
		// Image Box
		//
		class CImageBox : public CElement
		{
			FW_RTTI_SINGLE_INHERITANCE(CImageBox, CElement);

		public:
			void			Initialize();
			void			SetImage(const CTextureSPtr &Image) { m_Image = Image; }
			void			SetProperties(const CPropertyContainer &);
			void			Draw();

		private:
			CTextureSPtr	m_Image;
		};
	} 
}

#endif
