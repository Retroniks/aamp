// ----------------------------------------------------------------
// File: guiimage.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_IMAGE
#define FRAMEWORK_GUI_IMAGE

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
			RTTI_SINGLE_INHERITANCE(CImageBox, CElement);

		public:
			void			Initialize();
			void			SetProperties(const CPropertyContainer &);
			void			Draw();
			bool			OnMouseMove(const ivec2 &, const ivec2 &) { return false; }

			void			SetImage(const CTextureSPtr &Image) { m_Image = Image; }

		private:
			CTextureSPtr	m_Image;
		};
	} 
}

#endif
