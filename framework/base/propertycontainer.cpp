// ----------------------------------------------------------------
// File: propertycontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/sys.h>
#include <framework/base/libc.h>
#include "propertycontainer.h"

// ----------------------------------------------------------------
// Name:		CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::CVariant() : m_ValueType(T_UNASSIGNED), m_pStringValue(0x0)
{
}

// ----------------------------------------------------------------
// Name:		CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::CVariant(const CVariant &Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Name:		~CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::~CVariant()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::Clear()
{
	if (m_ValueType == T_STRING)
		SafeArrayDelete(m_pStringValue);

	m_ValueType = T_UNASSIGNED;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(int32 Value)
{
	Clear();

	m_IntValue = Value;
	m_ValueType = T_INT32;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(fp32 Value)
{
	Clear();

	m_FloatValue = Value;
	m_ValueType = T_FLOAT32;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const char *pValue)
{
	Clear();

	Assert(pValue != 0x0);

	int Length = StringLength(pValue);
	m_pStringValue = new char [Length + 1];
	StringCopy(m_pStringValue, pValue);

	m_ValueType = T_STRING;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(int32 &rValue) const
{
	rValue = m_IntValue;
	return m_ValueType == T_INT32;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(fp32 &rValue) const
{
	rValue = m_FloatValue;
	return m_ValueType == T_FLOAT32;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(const char *&rValue) const
{
	Assert(m_pStringValue != 0x0);
	rValue = m_pStringValue;
	return m_ValueType == T_STRING;
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::operator = (const CVariant &Other)
{
	switch (Other.m_ValueType)
	{
		case T_UNASSIGNED:
			break;
		case T_INT32:
			SetValue(Other.m_IntValue);
			break;
		case T_FLOAT32:
			SetValue(Other.m_IntValue);
			break;
		case T_STRING:
			SetValue(Other.m_pStringValue);
			break;
		default:
			Breakpoint();
	}

	if (m_ValueType == T_STRING)
		SetValue(Other.m_pStringValue);
	else
		m_IntValue = Other.m_IntValue;
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyContainer::CPropertyContainer()
{
}

// ----------------------------------------------------------------
// Name:		CPropertyContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyContainer::CPropertyContainer(const CPropertyContainer &Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyContainer::~CPropertyContainer()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::Clear()
{
	m_Variants.DeleteAndClear();
	m_Containers.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		SetVariant
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::SetVariant(KeyType Key, CVariant *pVariant)
{
	CVariantIterator It = m_Variants.Find(Key);

	if (It.IsValid())
	{
		delete *It;
		*It = pVariant;
	}
	else
		m_Variants[Key] = pVariant;
}

// ----------------------------------------------------------------
// Name:		SetContainer
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::SetContainer(KeyType Key, CPropertyContainer *pContainer)
{
	CContainerIterator It = m_Containers.Find(Key);

	if (It.IsValid())
	{
		delete *It;
		*It = pContainer;
	}
	else
		m_Containers[Key] = pContainer;
}

// ----------------------------------------------------------------
// Name:		RemoveVariant
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::RemoveVariant(KeyType Key)
{
	CVariantIterator It = m_Variants.Find(Key);

	if (It.IsValid())
		m_Variants.Erase(It);
}

// ----------------------------------------------------------------
// Name:		RemoveContainer
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::RemoveContainer(KeyType Key)
{
	CContainerIterator It = m_Containers.Find(Key);

	if (It.IsValid())
		m_Containers.Erase(It);
}

// ----------------------------------------------------------------
// Name:		GetVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant& NFramework::CPropertyContainer::GetVariant(KeyType Key)
{
	CVariantIterator It = m_Variants.Find(Key);
	if (It.IsValid())
		return **It;

	static CVariant EmptyVariant;
	EmptyVariant = CVariant();
	return EmptyVariant;
}

// ----------------------------------------------------------------
// Name:		GetVariant
// Description: None
// ----------------------------------------------------------------
const NFramework::CVariant& NFramework::CPropertyContainer::GetVariant(KeyType Key) const
{
	CConstVariantIterator It = m_Variants.Find(Key);
	if (It.IsValid())
		return **It;

	static CVariant EmptyVariant;
	return EmptyVariant;
}

// ----------------------------------------------------------------
// Name:		GetContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyContainer& NFramework::CPropertyContainer::GetContainer(KeyType Key)
{
	CContainerIterator It = m_Containers.Find(Key);
	if (It.IsValid())
		return **It;

	static CPropertyContainer EmptyContainer;
	EmptyContainer = CPropertyContainer();
	return EmptyContainer;
}

// ----------------------------------------------------------------
// Name:		GetContainer
// Description: None
// ----------------------------------------------------------------
const NFramework::CPropertyContainer& NFramework::CPropertyContainer::GetContainer(KeyType Key) const
{
	CConstContainerIterator It = m_Containers.Find(Key);
	if (It.IsValid())
		return **It;

	static CPropertyContainer EmptyContainer;
	return EmptyContainer;
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyContainer::operator = (const CPropertyContainer &Other)
{
	Clear();

	// Copy variants
	CConstVariantIterator VariantIt = Other.m_Variants.GetIterator();

	while (VariantIt.IsValid())
	{
		CVariant *pVariantCopy = new CVariant(**VariantIt);
		SetVariant(VariantIt.GetKey(), pVariantCopy);
		VariantIt.Step();
	}

	// Copy containers
	CConstContainerIterator ContainerIt = Other.m_Containers.GetIterator();

	while (ContainerIt.IsValid())
	{
		CPropertyContainer* pContainerCopy = new CPropertyContainer(**ContainerIt);
		SetContainer(ContainerIt.GetKey(), pContainerCopy);
		ContainerIt.Step();
	}
}
