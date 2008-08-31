// ----------------------------------------------------------------
// File: guielementcontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/propertyfile.h>
#include "guielementcontainer.h"

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiElementContainer::IsPointInside(const ivec2 &p) const
{
	if (m_Elements.IsNotEmpty())
		return m_Elements[0]->IsPointInside(p);

	return false;
}
