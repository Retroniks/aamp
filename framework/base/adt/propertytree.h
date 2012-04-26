// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertytree.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/hash.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/string.h>
#include "property.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FHashKey
// Description: uint32 wrapper
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FHashKey
{
public:
	F_FORCEINLINE FHashKey()										{ }
	F_FORCEINLINE FHashKey(uint32 Key) : m_Key(Key)					{ }
	F_FORCEINLINE FHashKey(const char* pKey)						{ m_Key = FHash32(FString(pKey).GetUpperCase()); }
	F_FORCEINLINE FHashKey(const FString& Key)						{ m_Key = FHash32(Key.GetUpperCase()); }

	F_FORCEINLINE operator int ()									{ return m_Key; }
	F_FORCEINLINE operator const int () const						{ return m_Key; }
	F_FORCEINLINE void operator = (const FHashKey& Other)			{ m_Key = Other.m_Key; }
	F_FORCEINLINE bool operator < (const FHashKey& Other) const		{ return m_Key < Other.m_Key; }
	F_FORCEINLINE bool operator == (const FHashKey& Other) const	{ return m_Key == Other.m_Key; }

private:
	uint32 m_Key;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyTree
// Description: Container with keys and values
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
class FPropertyTree
{
public:
	typedef const TKEY& LKeyCRef;
	typedef typename FMap<TKEY, FProperty*>::LIterator LPropertyIterator;
	typedef typename FMap<TKEY, FProperty*>::LConstIterator LConstPropertyIterator;
	typedef typename FMap<TKEY, FPropertyTree*>::LIterator LContainerIterator;
	typedef typename FMap<TKEY, FPropertyTree*>::LConstIterator LConstContainerIterator;

public:
	FPropertyTree();
	FPropertyTree(const FPropertyTree<TKEY>&);
	~FPropertyTree();

	// Clear
	void Clear();
	// Replace property at the specified key
	void SetProperty(LKeyCRef Key, FProperty*);
	// Replace property at the specified key
	void SetProperty(LKeyCRef Key, const FProperty&);
	// Replace node at the specified key
	void SetContainer(LKeyCRef Key, FPropertyTree*);
	// Replace node at the specified key
	void SetContainer(LKeyCRef Key, const FPropertyTree&);
	// Remove property
	void RemoveProperty(LKeyCRef Key);
	// Remove container
	void RemoveContainer(LKeyCRef Key);
	// Removes all container
	void RemoveAllContainers();
	// Merge with other
	void Join(const FPropertyTree<TKEY> &);

	// Returns true if the specified property is used
	bool IsPropertyKeyUsed(LKeyCRef Key) const;
	// Returns true if the specified container is used
	bool IsContainerKeyUsed(LKeyCRef Key) const;

	// Returns a reference to the specified property. If not existing a new property will be created
	FProperty& GetProperty(LKeyCRef Key);
	// Returns a const reference to the specified property
	const FProperty& GetProperty(LKeyCRef Key) const;
	// Returns a reference to the specified container. If not existing a new container will be created
	FPropertyTree& GetContainer(LKeyCRef Key);
	// Returns a const reference to the specified container
	const FPropertyTree& GetContainer(LKeyCRef Key) const;
	// Returns a reference to the container at the specified path (ROOT:FOO:BAR)
	FPropertyTree& GetContainerFromPath(LKeyCRef Path);
	// Returns a const reference to the container at the specified path (ROOT:FOO:BAR)
	const FPropertyTree& GetContainerFromPath(LKeyCRef Path) const;

	// Returns a property iterator
	LPropertyIterator GetPropertyIterator() { return m_Properties.GetIterator(); }
	// Returns a property const iterator
	LConstPropertyIterator GetPropertyIterator() const { return m_Properties.GetIterator(); }
	// Returns a subtree iterator
	LContainerIterator GetContainerIterator() { return m_Containers.GetIterator(); }
	// Returns a subtree const iterator
	LConstContainerIterator GetContainerIterator() const { return m_Containers.GetIterator(); }

	// Returns true if the number of properties and sub-trees are zero
	bool IsEmpty() const { return m_Properties.IsEmpty() && m_Containers.IsEmpty(); }
	// Returns the number of properties on this level
	int GetNumProperties() const { return m_Properties.GetSize(); }
	// Returns the number of sub-trees on this level
	int GetNumContainers() const { return m_Containers.GetSize(); }
	// Get a property value in a string format and returns true on success
	bool GetValueAsString(LKeyCRef Key, FString& rValue)	const;

	// Set a property value
	template <typename TVALUE> void SetValue(LKeyCRef Key, const TVALUE& rValue);
	// Get a property value and returns true on success
	template <typename TVALUE> bool GetValue(LKeyCRef Key, TVALUE& rValue) const;
	// Get a property value and returns true on success. If failed the supplied default value will be put into rValue
	template <typename TVALUE> bool GetValue(LKeyCRef Key, TVALUE& rValue, const TVALUE& DefaultValue) const;
	// Returns a property value, if not found an assertion will be triggered
	template <typename TVALUE> TVALUE GetValue(LKeyCRef Key) const;
	// Returns a property value, if not found the supplied default value will be returned
	template <typename TVALUE> TVALUE GetValue(LKeyCRef Key, const TVALUE& DefaultValue) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TVALUE> bool ParseFlags(LKeyCRef Key, TVALUE& rValue, const char** ppTbl, int BaseBit = 0) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TVALUE> TVALUE ParseFlags(LKeyCRef Key, const char** ppTbl, int BaseBit = 0) const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TENUM> TENUM ParseEnum(LKeyCRef Key, const char** ppTbl, TENUM Default, int Base = 0) const;

	// Copies the content of another property tree structure
	void operator = (const FPropertyTree<TKEY>&);

private:
	FMap<TKEY, FProperty*> m_Properties;
	FMap<TKEY, FPropertyTree*> m_Containers;
};

// Type definitions
typedef FStringUpper FStringKey;
typedef FPropertyTree<FHashKey> FPropertyTreeHashKey;
typedef FPropertyTree<FStringKey> FPropertyTreeStringKey;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyTree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FPropertyTree<TKEY>::FPropertyTree()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyTree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FPropertyTree<TKEY>::FPropertyTree(const FPropertyTree<TKEY>& Other)
{
	*this = Other;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FPropertyTree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FPropertyTree<TKEY>::~FPropertyTree()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::Clear()
{
	m_Properties.DeleteClear();
	m_Containers.DeleteClear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::SetProperty(LKeyCRef Key, FProperty* pProperty)
{
	LPropertyIterator It = m_Properties.Find(Key);

	if (It)
	{
		delete *It;
		*It = pProperty;
	}
	else
		m_Properties[Key] = pProperty;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::SetProperty(LKeyCRef Key, const FProperty& Property)
{
	SetProperty(Key, FNew FProperty(Property));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::SetContainer(LKeyCRef Key, FPropertyTree* pContainer)
{
	LContainerIterator It = m_Containers.Find(Key);

	if (It)
	{
		delete *It;
		*It = pContainer;
	}
	else
		m_Containers[Key] = pContainer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::SetContainer(LKeyCRef Key, const FPropertyTree& Container)
{
	SetContainer(Key, FNew FPropertyTree<TKEY>(Container));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::RemoveProperty(LKeyCRef Key)
{
	LPropertyIterator It = m_Properties.Find(Key);

	if (It)
	{
		delete *It;
		m_Properties.Remove(It);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::RemoveContainer(LKeyCRef Key)
{
	LContainerIterator It = m_Containers.Find(Key);

	if (It)
	{
		delete *It;
		m_Containers.Remove(It);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAllContainers
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::RemoveAllContainers()
{
	m_Containers.DeleteClear();
	m_Containers.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPropertyKeyUsed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
bool FPropertyTree<TKEY>::IsPropertyKeyUsed(LKeyCRef Key) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	return It;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsContainerKeyUsed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
bool FPropertyTree<TKEY>::IsContainerKeyUsed(LKeyCRef Key) const
{
	LConstContainerIterator It = m_Containers.Find(Key);
	return It;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FProperty& FPropertyTree<TKEY>::GetProperty(LKeyCRef Key)
{
	LPropertyIterator It = m_Properties.Find(Key);
	if (It)
		return **It;

	FProperty* pEmptyProperty = FNew FProperty;
	SetProperty(Key, pEmptyProperty);
	return *pEmptyProperty;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
const FProperty& FPropertyTree<TKEY>::GetProperty(LKeyCRef Key) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It)
		return **It;

	static FProperty EmptyProperty;
	return EmptyProperty;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainer(LKeyCRef Key)
{
	LContainerIterator It = m_Containers.Find(Key);
	if (It)
		return **It;

	FPropertyTree<TKEY> *pEmptyContainer = FNew FPropertyTree<TKEY>;
	SetContainer(Key, pEmptyContainer);
	return *pEmptyContainer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
const FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainer(LKeyCRef Key) const
{
	LConstContainerIterator It = m_Containers.Find(Key);
	if (It)
		return **It;

	static FPropertyTree<TKEY> EmptyContainer;
	return EmptyContainer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContainerFromPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainerFromPath(LKeyCRef Path)
{
	int iSeparator = Path.Find('/');
	if (iSeparator >= 0)
		return GetContainer(Path).GetContainerFromPath(Path.GetSubString(iSeparator + 1));
	else
		return GetContainer(Path);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContainerFromPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
const FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainerFromPath(LKeyCRef Path) const
{
	int iSeparator = Path.Find(':');
	if (iSeparator >= 0)
		return GetContainer(Path).GetContainerFromPath(Path.GetSubString(iSeparator + 1));
	else
		return GetContainer(Path);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::operator = (const FPropertyTree<TKEY> &Other)
{
	Clear();

	// Copy properties
	LConstPropertyIterator PropertyIt = Other.m_Properties.GetIterator();

	while (PropertyIt)
	{
		FProperty* pPropertyCopy = FNew FProperty(**PropertyIt);
		SetProperty(PropertyIt.GetKey(), pPropertyCopy);
		++PropertyIt;
	}

	// Copy containers
	LConstContainerIterator ContainerIt = Other.m_Containers.GetIterator();

	while (ContainerIt)
	{
		FPropertyTree<TKEY>* pContainerCopy = FNew FPropertyTree<TKEY>(**ContainerIt);
		SetContainer(ContainerIt.GetKey(), pContainerCopy);
		++ContainerIt;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
void FPropertyTree<TKEY>::SetValue(LKeyCRef Key, const TVALUE& rValue)
{
	FProperty* pProperty = FNew FProperty;
	pProperty->SetValue(rValue);
	SetProperty(Key, pProperty);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::GetValue(LKeyCRef Key, TVALUE& rValue) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It)
		return (*It)->GetValue(rValue);
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::GetValue(LKeyCRef Key, TVALUE& rValue, const TVALUE& DefaultValue) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It && (*It)->GetValue(rValue))
		return true;

	rValue = DefaultValue;
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
TVALUE FPropertyTree<TKEY>::GetValue(LKeyCRef Key) const
{
	TVALUE Value;

	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It && (*It)->GetValue(Value))
		return Value;

	F_ASSERT2(false, "FPropertyTree::GetValue failed. The specified key was not found.");
	return Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
TVALUE FPropertyTree<TKEY>::GetValue(LKeyCRef Key, const TVALUE& DefaultValue) const
{
	TVALUE Value;

	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It && (*It)->GetValue(Value))
		return Value;

	Value = DefaultValue;
	return Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::ParseFlags(LKeyCRef Key, TVALUE& rValue, const char** ppTbl, int BaseBit) const
{
	FString Str;
	FString FlagStr;

	if (!GetValue(Key, Str))
		return false;

	Str.ToLowerCase();

	for (int iChar = 0; iChar < Str.GetLength();)
	{
		// Get flag sign
		char Op = Str[iChar++];
		if (Op != '-' && Op != '+')
			return false;

		// Get flag string
		FlagStr.Clear();
		while (iChar < Str.GetLength() && Str[iChar] != '-' && Str[iChar] != '+')
		{
			char Char = Str[iChar++];
			F_ASSERT2(Char == FToLower(Char), "All flags should be in lower case");
			FlagStr += Char;
		}

		// Find flag string in lookup table
		if (FlagStr == "all")
		{
			if (Op == '+')
				rValue = ~0;
			else
				rValue = 0;
		}
		else
		{
			bool bFlagFound = false;
			for (int iTbl = 0; ppTbl[iTbl] != 0x0; iTbl++)
			{
				int BitValue = 1 << (BaseBit + iTbl);

				if (FlagStr == ppTbl[iTbl])
				{
					if (Op == '+')
						rValue |= BitValue;
					else
						rValue &= ~BitValue;

					bFlagFound = true;
					break;
				}
			}

			if (!bFlagFound)
				FTraceMessageDebugOnly("[FPropertyTree] '%s' is not a valid flag\n", FlagStr.GetPtr());
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TVALUE>
TVALUE FPropertyTree<TKEY>::ParseFlags(LKeyCRef Key, const char** ppTbl, int BaseBit) const
{
	TVALUE Value = 0;
	ParseFlags(Key, Value, ppTbl, BaseBit);
	return Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseEnum
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
template <typename TENUM>
TENUM FPropertyTree<TKEY>::ParseEnum(LKeyCRef Key, const char** ppTbl, TENUM Default, int Base) const
{
	FString Str;

	if (!GetValue(Key, Str))
		return Default;

	return Str.ParseEnum<TENUM>(ppTbl, Default, Base);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
bool FPropertyTree<TKEY>::GetValueAsString(LKeyCRef Key, FString& rValue) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It)
		return (*It)->GetValueAsString(rValue);
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Join
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKEY>
void FPropertyTree<TKEY>::Join(const FPropertyTree<TKEY>& Other)
{
	// Copy properties
	{
		LConstPropertyIterator It = Other.GetPropertyIterator();

		while (It)
		{
			SetProperty(It.GetKey(), **It);
			++It;
		}
	}

	// Copy containers
	{
		LConstContainerIterator It = Other.GetContainerIterator();

		while (It)
		{
			LKeyCRef Key = It.GetKey();

			if (IsContainerKeyUsed(Key))
				GetContainer(Key).Join(**It);
			else
				SetContainer(Key, FNew FPropertyTree<TKEY>(**It));

			++It;
		}
	}
}
