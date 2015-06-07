// ----------------------------------------------------------------
// File: propertytree.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/flagfield.h>
#include <framework/base/container/map.h>
#include "propertykey.h"
#include "property.h"

template <typename TKey>
class FPropertyTree;

// ----------------------------------------------------------------
// Class:		FPropertyTree
// Description: Container with keys and values
// ----------------------------------------------------------------
template <typename TKey>
class FPropertyNode
{
public:
	// Construct empty
	FPropertyNode() : m_pContainer(nullptr), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct container node
	FPropertyNode(FPropertyTree<TKey>* pContainer) : m_pContainer(pContainer), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct property node
	FPropertyNode(FProperty* pProperty) : m_pContainer(nullptr), m_pProperty(pProperty), m_nArrayLength(0) { }
	// Construct property array node
	FPropertyNode(FProperty* pProperty, int nArrayLength) : m_pContainer(nullptr), m_pProperty(pProperty), m_nArrayLength(nArrayLength) { }

	// Delete contents
	void Delete();
	// Clone node
	FPropertyNode<TKey> Clone() const;

	// Returns true if this is a container node
	bool IsContainer() const { return m_pContainer != nullptr; }
	// Returns true if this is a property node
	bool IsProperty() const { return m_pProperty != nullptr && m_nArrayLength == 0; }
	// Returns true if this is a property array node
	bool IsPropertyArray() const { return m_pProperty != nullptr && m_nArrayLength > 0; }

	// Returns a read-write pointer to the container
	FPropertyTree<TKey>& GetContainer() { F_ASSERT(IsContainer()); return *m_pContainer; }
	// Returns a read-only pointer to the container
	const FPropertyTree<TKey>& GetContainer() const { F_ASSERT(IsContainer()); return *m_pContainer; }
	// Returns a read-write pointer to the property
	FProperty& GetProperty() { F_ASSERT(IsProperty()); return *m_pProperty; }
	// Returns a read-only pointer to the property
	const FProperty& GetProperty() const { F_ASSERT(IsProperty()); return *m_pProperty; }
	// Returns a read-write pointer to the first property in an array
	FProperty* GetPropertyArray() { F_ASSERT(IsPropertyArray()); return m_pProperty; }
	// Returns a read-only pointer to the first property in an array
	const FProperty* GetPropertyArray() const { F_ASSERT(IsPropertyArray()); return m_pProperty; }
	// Returns the length of the property array
	int GetArrayLength() const { F_ASSERT(IsPropertyArray()); return m_nArrayLength; }

	// Equality comparison
	bool operator == (const FPropertyNode<TKey>&) const;
	// Inequality comparison
	bool operator != (const FPropertyNode<TKey>& Other) const { return !(*this == Other); }

private:
	FPropertyTree<TKey>* m_pContainer;
	FProperty* m_pProperty;
	int m_nArrayLength;
};

// ----------------------------------------------------------------
// Function:	~FPropertyNode
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyNode<TKey>::Delete()
{
	delete m_pContainer;
	if (m_nArrayLength > 0)
		delete [] m_pProperty;
	else
		delete m_pProperty;

	m_pContainer = nullptr;
	m_pProperty = nullptr;
	m_nArrayLength = 0;
}

// ----------------------------------------------------------------
// Function:	Clone
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyNode<TKey> FPropertyNode<TKey>::Clone() const
{
	FPropertyNode<TKey> Copy;

	if (m_nArrayLength > 0)
	{
		// Clone property array
		Copy.m_nArrayLength = m_nArrayLength;
		Copy.m_pProperty = new FProperty[m_nArrayLength];

		for (int i = 0; i < m_nArrayLength; i++)
			Copy.m_pProperty[i] = FProperty(m_pProperty[i]);
	}
	else if (m_pProperty)
	{
		// Clone property
		Copy.m_pProperty = new FProperty(*m_pProperty);
	}
	else if (m_pContainer)
	{
		// Clone container
		Copy.m_pContainer = new FPropertyTree<TKey>(*m_pContainer);
	}

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator==
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyNode<TKey>::operator == (const FPropertyNode<TKey>& Other) const
{
	if (m_nArrayLength > 0)
	{
		// Compare property array
		if (m_nArrayLength != Other.m_nArrayLength)
			return false;

		for (int i = 0; i < m_nArrayLength; i++)
		{
			if (m_pProperty[i] != Other.m_pProperty[i])
				return false;
		}

		return true;
	}
	else if (m_pProperty)
	{
		// Compare property
		return Other.m_pProperty != nullptr && *m_pProperty == *Other.m_pProperty;
	}
	else if (m_pContainer)
	{
		// Compare container
		return Other.m_pContainer != nullptr && *m_pContainer == *Other.m_pContainer;
	}

	// Other must be empty to be equal now
	return Other.m_nArrayLength == 0 && Other.m_pProperty == nullptr && Other.m_pContainer == nullptr;
}

// ----------------------------------------------------------------
// Class:		FPropertyTree
// Description: Container with keys and values
// ----------------------------------------------------------------
template <typename TKey>
class FPropertyTree
{
public:
	typedef const TKey& LKeyCRef;
	typedef FPropertyNode<TKey> LNode;
	typedef typename FMap<TKey, LNode>::LIterator LNodeIterator;
	typedef typename FMap<TKey, LNode>::LConstIterator LConstNodeIterator;

public:
	FPropertyTree();
	FPropertyTree(const FPropertyTree<TKey>&);
	FPropertyTree(FPropertyTree<TKey>&&);
	~FPropertyTree();

	// Clear
	void Clear();
	// Join with parent container. Properties existing in both containers is untouched
	void Join(const FPropertyTree<TKey>&);

	// Replace node at the specified key. A copy will be made of the supplied node
	void SetNode(LKeyCRef Key, const LNode&);
	// Replace node at the specified key with a property. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetProperty(LKeyCRef Key, FProperty*);
	// Replace node at the specified key with a property. A copy will be made of the supplied property
	void SetProperty(LKeyCRef Key, const FProperty&);
	// Replace node at the specified key with a container. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetContainer(LKeyCRef Key, FPropertyTree*);
	// Replace node at the specified key with a container. A copy will be made of the supplied container
	void SetContainer(LKeyCRef Key, const FPropertyTree&);
	// Replace node at the specified key with a property array. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetPropertyArray(LKeyCRef Key, FProperty*, int nProperties);

	// Remove node
	bool Remove(LKeyCRef Key);
	// Removes all containers
	void RemoveAllContainers();
	// Remove property
	LNodeIterator Remove(const LNodeIterator& It);

	// Returns a pointer to the specified node or nullptr if not found
	LNode* GetNode(LKeyCRef Key);
	// Returns a const reference to the specified property or nullptr if not found
	const LNode* GetNode(LKeyCRef Key) const;
	// Returns a reference to the specified property. If not existing a new property will be created
	FProperty& GetProperty(LKeyCRef Key);
	// Returns a const reference to the specified property
	const FProperty& GetProperty(LKeyCRef Key) const;
	// Returns a reference to the specified container. If not existing a new container will be created
	FPropertyTree& GetContainer(LKeyCRef Key);
	// Returns a const reference to the specified container or an empty container if not found
	const FPropertyTree& GetContainer(LKeyCRef Key) const;
	// Returns a pointer to the container at the specified path (ROOT:FOO:BAR) or inserts empty containers if not found
	FPropertyTree& GetContainerFromPath(LKeyCRef Path);
	// Returns a const reference to the container at the specified path (ROOT:FOO:BAR) or an empty container if not found
	const FPropertyTree& GetContainerFromPath(LKeyCRef Path) const;
	// Returns a read-write iterator
	LNodeIterator GetIterator() { return m_Nodes.GetIterator(); }
	// Returns a read-only iterator
	LConstNodeIterator GetIterator() const { return m_Nodes.GetIterator(); }
	// Get a property value in a string format and returns true on success
	bool GetValueAsString(LKeyCRef Key, FString& rValue) const;
	// Returns the number of nodes
	int GetNumNodes() const { return m_Nodes.GetNum(); }
	// Returns the number of nodes that are subcontainers
	int GetNumContainers() const;

	// Returns true if the number of properties and subcontainer are zero
	bool IsEmpty() const { return m_Nodes.IsEmpty(); }
	// Returns true if the specified key is used
	bool IsKeyUsed(LKeyCRef Key) const { return m_Nodes.Find(Key).IsValid(); }
	// Returns true if the specified key is a container
	bool IsContainer(LKeyCRef Key) const;
	// Returns true if the specified key is a property
	bool IsProperty(LKeyCRef Key) const;
	// Returns true if the specified key is a property array
	bool IsPropertyArray(LKeyCRef Key) const;

	// Set a property value
	template <typename TValue> void SetValue(LKeyCRef Key, const TValue& rValue);
	// Get a property value and returns true on success
	template <typename TValue> bool GetValue(LKeyCRef Key, TValue& rValue) const;
	// Get a property value and returns true on success. If failed the supplied default value will be put into rValue
	template <typename TValue> bool GetValue(LKeyCRef Key, TValue& rValue, const TValue& DefaultValue) const;
	// Returns a property value, if not found an assertion will be triggered
	template <typename TValue> TValue GetValue(LKeyCRef Key) const;
	// Returns a property value, if not found the supplied default value will be returned
	template <typename TValue> TValue GetValue(LKeyCRef Key, const TValue& DefaultValue) const;
	// Get a property array value and returns true on success
	template <typename TValue> bool GetArrayValues(LKeyCRef Key, FArray<TValue>& rArrayValues) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TValue> bool ParseFlags(LKeyCRef Key, const char** ppTbl, TValue& rValue, int BaseBit = 0) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TEnum> bool ParseFlags(LKeyCRef Key, const char** ppTbl, FFlagField<TEnum>& rFlagField, int BaseBit = 0) const;
	//// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	//template <typename TValue> TValue ParseFlags(LKeyCRef Key, const char** ppTbl, TValue DefaultFlags, int BaseBit = 0) const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TEnum> TEnum ParseEnum(LKeyCRef Key, const char** ppTbl, TEnum Default, int Base = 0) const;

	// Copies the content of another property tree structure
	void operator = (const FPropertyTree<TKey>&);
	// Equality comparison
	bool operator == (const FPropertyTree<TKey>& Other) const { return m_Nodes == Other.m_Nodes; }
	// Inequality comparison
	bool operator != (const FPropertyTree<TKey>& Other) const { return m_Nodes != Other.m_Nodes; }

	// Compatibility with range-based for loops in C++11
	LNode* begin() { return m_Nodes.GetPtr(); }
	LNode* end() { return m_Nodes.GetPtr() + m_Nodes.GetNum(); }
	const LNode* begin() const { return m_Nodes.GetPtr(); }
	const LNode* end() const { return m_Nodes.GetPtr() + m_Nodes.GetNum(); }

private:
	FMap<TKey, LNode> m_Nodes;
};

// Type definitions
typedef FPropertyTree<FHashKey> FPropertyTreeHashKey;
typedef FPropertyTree<FStringKey> FPropertyTreeStringKey;

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>::FPropertyTree()
{
}

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>::FPropertyTree(const FPropertyTree<TKey>& Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>::FPropertyTree(FPropertyTree<TKey>&& rOther) : m_Nodes((FMap<TKey, LNode>&&)rOther.m_Nodes)
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>::~FPropertyTree()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::Clear()
{
	for (auto It = GetIterator(); It; ++It)
		It->Delete();

	m_Nodes.Clear();
}

// ----------------------------------------------------------------
// Function:	Join
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::Join(const FPropertyTree<TKey>& Parent)
{
	for (auto ParentIt = Parent.GetIterator(); ParentIt; ++ParentIt)
	{
		auto Key = ParentIt.GetKey();
		auto pChildNode = GetNode(Key);

		if (pChildNode == nullptr)
			SetNode(Key, *ParentIt);
		else if (ParentIt->IsContainer() && pChildNode->IsContainer())
			pChildNode->GetContainer().Join(ParentIt->GetContainer());
	}
}

// ----------------------------------------------------------------
// Function:	SetNode
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetNode(LKeyCRef Key, const LNode& Node)
{
	m_Nodes[Key] = Node.Clone();
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetProperty(LKeyCRef Key, FProperty* pProperty)
{
	auto It = m_Nodes.Find(Key);

	if (It)
	{
		It->Delete();
		*It = LNode(pProperty);
	}
	else
		m_Nodes[Key] = LNode(pProperty);
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetProperty(LKeyCRef Key, const FProperty& Property)
{
	SetProperty(Key, new FProperty(Property));
}

// ----------------------------------------------------------------
// Function:	SetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetContainer(LKeyCRef Key, FPropertyTree* pContainer)
{
	auto It = m_Nodes.Find(Key);

	if (It)
	{
		It->Delete();
		*It = LNode(pContainer);
	}
	else
		m_Nodes[Key] = LNode(pContainer);
}

// ----------------------------------------------------------------
// Function:	SetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetContainer(LKeyCRef Key, const FPropertyTree& Container)
{
	SetContainer(Key, new FPropertyTree<TKey>(Container));
}

// ----------------------------------------------------------------
// Function:	SetPropertyArray
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::SetPropertyArray(LKeyCRef Key, FProperty* pProperties, int nProperties)
{
#ifdef F_ENABLE_ASSERT
	F_ASSERT(nProperties > 0);
	for (int i = 1; i < nProperties; i++)
		F_ASSERT(pProperties[0].GetType() == pProperties[i].GetType());
#endif	

	auto It = m_Nodes.Find(Key);

	if (It)
	{
		It->Delete();
		*It = LNode(pProperties, nProperties);
	}
	else
		m_Nodes[Key] = LNode(pProperties, nProperties);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyTree<TKey>::Remove(LKeyCRef Key)
{
	auto It = m_Nodes.Find(Key);

	if (It)
	{
		Remove(It);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	RemoveAllContainers
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::RemoveAllContainers()
{
	for (auto It = GetIterator(); It;)
	{
		if (It->IsContainer())
			It = Remove(It);
		else
			++It;
	}
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
typename FPropertyTree<TKey>::LNodeIterator FPropertyTree<TKey>::Remove(const LNodeIterator& It)
{
	if (It)
	{
		It->Delete();
		return m_Nodes.Remove(It);
	}
	else
		return LNodeIterator();
}

// ----------------------------------------------------------------
// Function:	GetNode
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyNode<TKey>* FPropertyTree<TKey>::GetNode(LKeyCRef Key)
{
	auto It = m_Nodes.Find(Key);
	if (It)
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetNode
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyNode<TKey>* FPropertyTree<TKey>::GetNode(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	if (It)
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FProperty& FPropertyTree<TKey>::GetProperty(LKeyCRef Key)
{
	auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty())
		return It->GetProperty();

	FProperty* pEmptyProperty = new FProperty;
	SetProperty(Key, pEmptyProperty);
	return *pEmptyProperty;
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
const FProperty& FPropertyTree<TKey>::GetProperty(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty())
		return It->GetProperty();

	static FProperty EmptyProperty;
	return EmptyProperty;
}

// ----------------------------------------------------------------
// Function:	GetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>& FPropertyTree<TKey>::GetContainer(LKeyCRef Key)
{
	auto It = m_Nodes.Find(Key);
	if (It && It->IsContainer())
		return It->GetContainer();

	FPropertyTree<TKey>* pEmptyContainer = new FPropertyTree<TKey>;
	SetContainer(Key, pEmptyContainer);
	return *pEmptyContainer;
}

// ----------------------------------------------------------------
// Function:	GetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyTree<TKey>& FPropertyTree<TKey>::GetContainer(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	if (It && It->IsContainer())
		return It->GetContainer();

	static FPropertyTree<TKey> EmptyContainer;
	return EmptyContainer;
}

// ----------------------------------------------------------------
// Function:	GetContainerFromPath
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyTree<TKey>& FPropertyTree<TKey>::GetContainerFromPath(LKeyCRef Path)
{
	int iSeparator = Path.Find(':');
	if (iSeparator >= 0)
		return GetContainer(Path.GetSubstring(0, iSeparator)).GetContainerFromPath(Path.GetSubstring(iSeparator + 1));
	else
		return GetContainer(Path);
}

// ----------------------------------------------------------------
// Function:	GetContainerFromPath
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyTree<TKey>& FPropertyTree<TKey>::GetContainerFromPath(LKeyCRef Path) const
{
	int iSeparator = Path.Find(':');
	if (iSeparator >= 0)
		return GetContainer(Path.GetSubstring(0, iSeparator)).GetContainerFromPath(Path.GetSubstring(iSeparator + 1));
	else
		return GetContainer(Path);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyTree<TKey>::operator = (const FPropertyTree<TKey> &Other)
{
	Clear();

	for (auto It = Other.GetIterator(); It; ++It)
		SetNode(It.GetKey(), *It);
}

// ----------------------------------------------------------------
// Function:	IsContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyTree<TKey>::IsContainer(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsContainer();
}

// ----------------------------------------------------------------
// Function:	IsProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyTree<TKey>::IsProperty(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsProperty();
}

// ----------------------------------------------------------------
// Function:	IsPropertyArray
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyTree<TKey>::IsPropertyArray(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsPropertyArray();
}

// ----------------------------------------------------------------
// Function:	GetValueAsString
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyTree<TKey>::GetValueAsString(LKeyCRef Key, FString& rValue) const
{
	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty())
		return It->GetProperty().GetValueAsString(rValue);
	return false;
}

// ----------------------------------------------------------------
// Function:	GetNumContainers
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
int FPropertyTree<TKey>::GetNumContainers() const
{
	int nContainers = 0;
	for (auto It = GetIterator(); It; ++It)
	{
		if (It->IsContainer())
			nContainers++;
	}
	return nContainers;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
void FPropertyTree<TKey>::SetValue(LKeyCRef Key, const TValue& rValue)
{
	FProperty* pProperty = new FProperty;
	pProperty->SetValue(rValue);
	SetProperty(Key, pProperty);
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyTree<TKey>::GetValue(LKeyCRef Key, TValue& rValue) const
{
	auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty())
		return It->GetProperty().GetValue(rValue);
	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyTree<TKey>::GetValue(LKeyCRef Key, TValue& rValue, const TValue& DefaultValue) const
{
	auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty() && It->GetProperty().GetValue(rValue))
		return true;

	rValue = DefaultValue;
	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
TValue FPropertyTree<TKey>::GetValue(LKeyCRef Key) const
{
	TValue Value;

	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	F_ASSERT2(false, "FPropertyTree::GetValue failed. The specified key was not found.");
	return TValue();
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
TValue FPropertyTree<TKey>::GetValue(LKeyCRef Key, const TValue& DefaultValue) const
{
	TValue Value;

	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	return DefaultValue;
}

// ----------------------------------------------------------------
// Function:	GetArrayValues
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyTree<TKey>::GetArrayValues(LKeyCRef Key, FArray<TValue>& rArrayValues) const
{
	rArrayValues.Clear();

	auto It = m_Nodes.Find(Key);
	if (It && It->IsPropertyArray())
	{
		const auto pPropertyArray = It->GetPropertyArray();
		const auto nArrayLength = It->GetArrayLength();

		rArrayValues.SetNum(nArrayLength);

		for (int i = 0; i < nArrayLength; i++)
		{
			if (!pPropertyArray[i].GetValue(rArrayValues[i]))
				return false;
		}

		return true;
	}
	return false;

}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyTree<TKey>::ParseFlags(LKeyCRef Key, const char** ppTbl, TValue& rValue, int BaseBit) const
{
	FString Str;
	FString FlagStr;

	if (!GetValue(Key, Str))
		return false;

	return Str.ParseFlags(rValue, ppTbl, BaseBit);
}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TEnum>
bool FPropertyTree<TKey>::ParseFlags(LKeyCRef Key, const char** ppTbl, FFlagField<TEnum>& rFlagField, int BaseBit) const
{
	uint64 Flags = rFlagField.GetValue();
	bool bResult = ParseFlags(Key, ppTbl, Flags, BaseBit);
	rFlagField = TEnum(Flags);
	return bResult;
}

//// ----------------------------------------------------------------
//// Function:	ParseFlags
//// Description: N/A
//// ----------------------------------------------------------------
//template <typename TKey>
//template <typename TValue>
//TValue FPropertyTree<TKey>::ParseFlags(LKeyCRef Key, const char** ppTbl, TValue DefaultFlags, int BaseBit) const
//{
//	TValue Value = DefaultFlags;
//	ParseFlags(Key, Value, ppTbl, BaseBit);
//	return Value;
//}

// ----------------------------------------------------------------
// Function:	ParseEnum
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TEnum>
TEnum FPropertyTree<TKey>::ParseEnum(LKeyCRef Key, const char** ppTbl, TEnum Default, int Base) const
{
	FString Str;

	if (!GetValue(Key, Str))
		return Default;

	return Str.ParseEnum<TEnum>(ppTbl, Base);
}
