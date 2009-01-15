// ----------------------------------------------------------------
// File: guielementcontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/file.h>
#include <framework/base/classfactory.h>
#include <framework/base/propertyfile.h>
#include "guielementcontainer.h"

using namespace NFramework;
using namespace NGui;

FW_REGISTER_CLASS(CElementContainer);

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool CElementContainer::IsPointInside(const ivec2 &p) const
{
	ivec2 p2 = p - (m_Position + m_Margin);

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->IsPointInside(p2))
			return true;

	return false;
}
