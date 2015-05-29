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

template <typename TKEY>
class FPropertyTree;

// ----------------------------------------------------------------
// Class:		FPropertyTree
// Description: Container with keys and values
// ----------------------------------------------------------------
template <typename TKEY>
class FPropertyNode
{
public:
	// Construct empty
	FPropertyNode() : m_pContainer(nullptr), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct container node
	FPropertyNode(FPropertyTree<TKEY>* pContainer) : m_pContainer(pContainer), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct property node
	FPropertyNode(FProperty* pProperty) : m_pContainer(nullptr), m_pProperty(pProperty), m_nArrayLength(0) { }
	// Construct property array node
	FPropertyNode(FProperty* pProperty, int nArrayLength) : m_pContainer(nullptr), m_pProperty(pProperty), m_nArrayLength(nArrayLength) { }

	// Delete contents
	void Delete();
	// Clone node
	FPropertyNode<TKEY> Clone() const;

	// Returns true if this is a container node
	bool IsContainer() const { return m_pContainer != nullptr; }
	// Returns true if this is a property node
	bool IsProperty() const { return m_pProperty != nullptr && m_nArrayLength == 0; }
	// Returns true if this is a property array node
	bool IsPropertyArray() const { return m_pProperty != nullptr && m_nArrayLength > 0; }

	// Returns a read-write pointer to the container
	FPropertyTree<TKEY>& GetContainer() { F_ASSERT(IsContainer()); return *m_pContainer; }
	// Returns a read-only pointer to the container
	const FPropertyTree<TKEY>& GetContainer() const { F_ASSERT(IsContainer()); return *m_pContainer; }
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

private:
	FPropertyTree<TKEY>* m_pContainer;
	FProperty* m_pProperty;
	int m_nArrayLength;
};

// ----------------------------------------------------------------
// Function:	~FPropertyNode
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyNode<TKEY>::Delete()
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
template <typename TKEY>
FPropertyNode<TKEY> FPropertyNode<TKEY>::Clone() const
{
	FPropertyNode<TKEY> Copy;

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
		Copy.m_pContainer = new FPropertyTree<TKEY>(*m_pContainer);
	}

	return Copy;
}

// ----------------------------------------------------------------
// Class:		FPropertyTree
// Description: Container with keys and values
// ----------------------------------------------------------------
template <typename TKEY>
class FPropertyTree
{
public:
	typedef const TKEY& LKeyCRef;
	typedef FPropertyNode<TKEY> LNode;
	typedef typename FMap<TKEY, LNode>::LIterator LNodeIterator;
	typedef typename FMap<TKEY, LNode>::LConstIterator LConstNodeIterator;

public:
	FPropertyTree();
	FPropertyTree(const FPropertyTree<TKEY>&);
	FPropertyTree(FPropertyTree<TKEY>&&);
	~FPropertyTree();

	// Clear
	void Clear();
	// Join with parent container. Properties existing in both containers is untouched
	void Join(const FPropertyTree<TKEY>&);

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
	template <typename TVALUE> void SetValue(LKeyCRef Key, const TVALUE& rValue);
	// Get a property value and returns true on success
	template <typename TVALUE> bool GetValue(LKeyCRef Key, TVALUE& rValue) const;
	// Get a property value and returns true on success. If failed the supplied default value will be put into rValue
	template <typename TVALUE> bool GetValue(LKeyCRef Key, TVALUE& rValue, const TVALUE& DefaultValue) const;
	// Returns a property value, if not found an assertion will be triggered
	template <typename TVALUE> TVALUE GetValue(LKeyCRef Key) const;
	// Returns a property value, if not found the supplied default value will be returned
	template <typename TVALUE> TVALUE GetValue(LKeyCRef Key, const TVALUE& DefaultValue) const;
	// Get a property array value and returns true on success
	template <typename TVALUE> bool GetArrayValues(LKeyCRef Key, FArray<TVALUE>& rArrayValues) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TVALUE> bool ParseFlags(LKeyCRef Key, const char** ppTbl, TVALUE& rValue, int BaseBit = 0) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TENUM> bool ParseFlags(LKeyCRef Key, const char** ppTbl, FFlagField<TENUM>& rFlagField, int BaseBit = 0) const;
	//// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	//template <typename TVALUE> TVALUE ParseFlags(LKeyCRef Key, const char** ppTbl, TVALUE DefaultFlags, int BaseBit = 0) const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TENUM> TENUM ParseEnum(LKeyCRef Key, const char** ppTbl, TENUM Default, int Base = 0) const;

	// Copies the content of another property tree structure
	void operator = (const FPropertyTree<TKEY>&);

	// Compatibility with range-based for loops in C++11
	LNode* begin() { return m_Nodes.GetPtr(); }
	LNode* end() { return m_Nodes.GetPtr() + m_Nodes.GetNum(); }
	const LNode* begin() const { return m_Nodes.GetPtr(); }
	const LNode* end() const { return m_Nodes.GetPtr() + m_Nodes.GetNum(); }

private:
	FMap<TKEY, LNode> m_Nodes;
};

// Type definitions
typedef FPropertyTree<FHashKey> FPropertyTreeHashKey;
typedef FPropertyTree<FStringKey> FPropertyTreeStringKey;

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
FPropertyTree<TKEY>::FPropertyTree()
{
}

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
FPropertyTree<TKEY>::FPropertyTree(const FPropertyTree<TKEY>& Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
FPropertyTree<TKEY>::FPropertyTree(FPropertyTree<TKEY>&& rOther) : m_Nodes((FMap<TKEY, LNode>&&)rOther.m_Nodes)
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyTree
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
FPropertyTree<TKEY>::~FPropertyTree()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyTree<TKEY>::Clear()
{
	for (auto It = GetIterator(); It; ++It)
		It->Delete();

	m_Nodes.Clear();
}

// ----------------------------------------------------------------
// Function:	Join
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyTree<TKEY>::Join(const FPropertyTree<TKEY>& Parent)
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
template <typename TKEY>
void FPropertyTree<TKEY>::SetNode(LKeyCRef Key, const LNode& Node)
{
	m_Nodes[Key] = Node.Clone();
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyTree<TKEY>::SetProperty(LKeyCRef Key, FProperty* pProperty)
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
template <typename TKEY>
void FPropertyTree<TKEY>::SetProperty(LKeyCRef Key, const FProperty& Property)
{
	SetProperty(Key, new FProperty(Property));
}

// ----------------------------------------------------------------
// Function:	SetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyTree<TKEY>::SetContainer(LKeyCRef Key, FPropertyTree* pContainer)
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
template <typename TKEY>
void FPropertyTree<TKEY>::SetContainer(LKeyCRef Key, const FPropertyTree& Container)
{
	SetContainer(Key, new FPropertyTree<TKEY>(Container));
}

// ----------------------------------------------------------------
// Function:	SetPropertyArray
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
void FPropertyTree<TKEY>::SetPropertyArray(LKeyCRef Key, FProperty* pProperties, int nProperties)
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
template <typename TKEY>
bool FPropertyTree<TKEY>::Remove(LKeyCRef Key)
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
template <typename TKEY>
void FPropertyTree<TKEY>::RemoveAllContainers()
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
template <typename TKEY>
typename FPropertyTree<TKEY>::LNodeIterator FPropertyTree<TKEY>::Remove(const LNodeIterator& It)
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
template <typename TKEY>
FPropertyNode<TKEY>* FPropertyTree<TKEY>::GetNode(LKeyCRef Key)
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
template <typename TKEY>
const FPropertyNode<TKEY>* FPropertyTree<TKEY>::GetNode(LKeyCRef Key) const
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
template <typename TKEY>
FProperty& FPropertyTree<TKEY>::GetProperty(LKeyCRef Key)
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
template <typename TKEY>
const FProperty& FPropertyTree<TKEY>::GetProperty(LKeyCRef Key) const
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
template <typename TKEY>
FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainer(LKeyCRef Key)
{
	auto It = m_Nodes.Find(Key);
	if (It && It->IsContainer())
		return It->GetContainer();

	FPropertyTree<TKEY>* pEmptyContainer = new FPropertyTree<TKEY>;
	SetContainer(Key, pEmptyContainer);
	return *pEmptyContainer;
}

// ----------------------------------------------------------------
// Function:	GetContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
const FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainer(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	if (It && It->IsContainer())
		return It->GetContainer();

	static FPropertyTree<TKEY> EmptyContainer;
	return EmptyContainer;
}

// ----------------------------------------------------------------
// Function:	GetContainerFromPath
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainerFromPath(LKeyCRef Path)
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
template <typename TKEY>
const FPropertyTree<TKEY>& FPropertyTree<TKEY>::GetContainerFromPath(LKeyCRef Path) const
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
template <typename TKEY>
void FPropertyTree<TKEY>::operator = (const FPropertyTree<TKEY> &Other)
{
	Clear();

	for (auto It = Other.GetIterator(); It; ++It)
		SetNode(It.GetKey(), *It);
}

// ----------------------------------------------------------------
// Function:	IsContainer
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
bool FPropertyTree<TKEY>::IsContainer(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsContainer();
}

// ----------------------------------------------------------------
// Function:	IsProperty
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
bool FPropertyTree<TKEY>::IsProperty(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsProperty();
}

// ----------------------------------------------------------------
// Function:	IsPropertyArray
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
bool FPropertyTree<TKEY>::IsPropertyArray(LKeyCRef Key) const
{
	const auto It = m_Nodes.Find(Key);
	return It && It->IsPropertyArray();
}

// ----------------------------------------------------------------
// Function:	GetValueAsString
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
bool FPropertyTree<TKEY>::GetValueAsString(LKeyCRef Key, FString& rValue) const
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
template <typename TKEY>
int FPropertyTree<TKEY>::GetNumContainers() const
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
template <typename TKEY>
template <typename TVALUE>
void FPropertyTree<TKEY>::SetValue(LKeyCRef Key, const TVALUE& rValue)
{
	FProperty* pProperty = new FProperty;
	pProperty->SetValue(rValue);
	SetProperty(Key, pProperty);
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::GetValue(LKeyCRef Key, TVALUE& rValue) const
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
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::GetValue(LKeyCRef Key, TVALUE& rValue, const TVALUE& DefaultValue) const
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
template <typename TKEY>
template <typename TVALUE>
TVALUE FPropertyTree<TKEY>::GetValue(LKeyCRef Key) const
{
	TVALUE Value;

	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	F_ASSERT2(false, "FPropertyTree::GetValue failed. The specified key was not found.");
	return TVALUE();
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
template <typename TVALUE>
TVALUE FPropertyTree<TKEY>::GetValue(LKeyCRef Key, const TVALUE& DefaultValue) const
{
	TVALUE Value;

	const auto It = m_Nodes.Find(Key);
	if (It && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	return DefaultValue;
}

// ----------------------------------------------------------------
// Function:	GetArrayValues
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::GetArrayValues(LKeyCRef Key, FArray<TVALUE>& rArrayValues) const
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
template <typename TKEY>
template <typename TVALUE>
bool FPropertyTree<TKEY>::ParseFlags(LKeyCRef Key, const char** ppTbl, TVALUE& rValue, int BaseBit) const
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
template <typename TKEY>
template <typename TENUM>
bool FPropertyTree<TKEY>::ParseFlags(LKeyCRef Key, const char** ppTbl, FFlagField<TENUM>& rFlagField, int BaseBit) const
{
	uint64 Flags = rFlagField.GetValue();
	bool bResult = ParseFlags(Key, ppTbl, Flags, BaseBit);
	rFlagField = TENUM(Flags);
	return bResult;
}

//// ----------------------------------------------------------------
//// Function:	ParseFlags
//// Description: N/A
//// ----------------------------------------------------------------
//template <typename TKEY>
//template <typename TVALUE>
//TVALUE FPropertyTree<TKEY>::ParseFlags(LKeyCRef Key, const char** ppTbl, TVALUE DefaultFlags, int BaseBit) const
//{
//	TVALUE Value = DefaultFlags;
//	ParseFlags(Key, Value, ppTbl, BaseBit);
//	return Value;
//}

// ----------------------------------------------------------------
// Function:	ParseEnum
// Description: N/A
// ----------------------------------------------------------------
template <typename TKEY>
template <typename TENUM>
TENUM FPropertyTree<TKEY>::ParseEnum(LKeyCRef Key, const char** ppTbl, TENUM Default, int Base) const
{
	FString Str;

	if (!GetValue(Key, Str))
		return Default;

	return Str.ParseEnum<TENUM>(ppTbl, Base);
}
