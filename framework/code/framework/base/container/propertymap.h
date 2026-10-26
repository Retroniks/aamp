// ----------------------------------------------------------------
// File: propertymap.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/flagfield.h>
#include <framework/base/container/flatmap.h>
#include "propertykey.h"
#include "property.h"

template <typename TKey>
class FPropertyMap;

// ----------------------------------------------------------------
// Class:		FPropertyMapValue
// Description:	Can either be another map, a property or an array of values
// ----------------------------------------------------------------
template <typename TKey>
class FPropertyMapValue
{
public:
	// Construct empty
	FPropertyMapValue() : m_pMap(nullptr), m_pArray(nullptr), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct property value
	FPropertyMapValue(FProperty* pProperty) : m_pMap(nullptr), m_pArray(nullptr), m_pProperty(pProperty), m_nArrayLength(0) { }
	// Construct map value
	FPropertyMapValue(FPropertyMap<TKey>* pMap) : m_pMap(pMap), m_pArray(nullptr), m_pProperty(nullptr), m_nArrayLength(0) { }
	// Construct array value
	FPropertyMapValue(FPropertyMapValue<TKey>* pArray, int nArrayLength) : m_pMap(nullptr), m_pArray(pArray), m_pProperty(nullptr), m_nArrayLength(nArrayLength) { }

	// Delete contents
	void Delete();
	// Clone
	FPropertyMapValue<TKey> Clone() const;

	// Returns true if this is a property value
	bool IsProperty() const { return m_pProperty != nullptr; }
	// Returns true if this is a map value
	bool IsMap() const { return m_pMap != nullptr; }
	// Returns true if this is an array value
	bool IsArray() const { return m_pArray != nullptr; }
	// Returns true if this value is unset
	bool IsEmpty() const { return m_pProperty == nullptr && m_pMap == nullptr && m_pArray == nullptr; }

	// Returns a read-write pointer to the property
	FProperty& GetProperty() { F_ASSERT(IsProperty()); return *m_pProperty; }
	// Returns a read-only pointer to the property
	const FProperty& GetProperty() const { F_ASSERT(IsProperty()); return *m_pProperty; }

	// Returns a read-write pointer to the map
	FPropertyMap<TKey>& GetMap() { F_ASSERT(IsMap()); return *m_pMap; }
	// Returns a read-only pointer to the map
	const FPropertyMap<TKey>& GetMap() const { F_ASSERT(IsMap()); return *m_pMap; }
	// Returns a read-write pointer to the first array value in an array
	FPropertyMapValue* GetArray() { F_ASSERT(IsArray()); return m_pArray; }
	// Returns a read-only pointer to the first array value in an array
	const FPropertyMapValue* GetArray() const { F_ASSERT(IsArray()); return m_pArray; }
	// Returns the length of the property array
	int GetArrayLength() const { F_ASSERT(IsArray()); return m_nArrayLength; }

	// Equality comparison
	bool operator == (const FPropertyMapValue<TKey>&) const;
	// Inequality comparison
	bool operator != (const FPropertyMapValue<TKey>& Other) const { return !(*this == Other); }

private:
	FPropertyMap<TKey>* m_pMap;
	FPropertyMapValue<TKey>* m_pArray;
	FProperty* m_pProperty;
	int m_nArrayLength;
};

// ----------------------------------------------------------------
// Function:	~FPropertyMapValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMapValue<TKey>::Delete()
{
	for (int i = 0; i < m_nArrayLength; i++)
		m_pArray[i].Delete();

	delete [] m_pArray;
	delete m_pProperty;
	delete m_pMap;

	m_pMap = nullptr;
	m_pProperty = nullptr;
	m_pArray = nullptr;
	m_nArrayLength = 0;
}

// ----------------------------------------------------------------
// Function:	Clone
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMapValue<TKey> FPropertyMapValue<TKey>::Clone() const
{
	FPropertyMapValue<TKey> Copy;

	if (m_pArray != nullptr)
	{
		// Clone property array
		Copy.m_nArrayLength = m_nArrayLength;
		Copy.m_pArray = new FPropertyMapValue<TKey> [m_nArrayLength];

		for (int i = 0; i < m_nArrayLength; i++)
			Copy.m_pArray[i] = m_pArray[i].Clone();
	}
	else if (m_pProperty)
	{
		// Clone property
		Copy.m_pProperty = new FProperty(*m_pProperty);
	}
	else if (m_pMap)
	{
		// Clone container
		Copy.m_pMap = new FPropertyMap<TKey>(*m_pMap);
	}

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMapValue<TKey>::operator == (const FPropertyMapValue<TKey>& Other) const
{
	if (m_pArray != nullptr)
	{
		// Compare property array
		if (m_nArrayLength != Other.m_nArrayLength)
			return false;

		for (int i = 0; i < m_nArrayLength; i++)
		{
			if (m_pArray[i] != Other.m_pArray[i])
				return false;
		}

		return true;
	}
	else if (m_pProperty)
	{
		// Compare property
		return Other.m_pProperty != nullptr && *m_pProperty == *Other.m_pProperty;
	}
	else if (m_pMap)
	{
		// Compare container
		return Other.m_pMap != nullptr && *m_pMap == *Other.m_pMap;
	}

	// Other must be empty to be equal now
	return Other.m_pArray == nullptr && Other.m_pProperty == nullptr && Other.m_pMap == nullptr;
}

// ----------------------------------------------------------------
// Class:		FPropertyMap
// Description:	Map with keys and values
// ----------------------------------------------------------------
template <typename TKey>
class FPropertyMap
{
public:
	using LKeyCRef = const TKey&;
	using LKeyType = TKey;
	using LValueType = FPropertyMapValue<TKey>;
	using LMapType = FFlatMap<TKey, LValueType>;
	using LValueIterator = LMapType::LIterator;
	using LConstValueIterator = LMapType::LConstIterator;

public:
	FPropertyMap();
	FPropertyMap(const FPropertyMap<TKey>&);
	FPropertyMap(FPropertyMap<TKey>&&) noexcept;
	~FPropertyMap();

	// Clear
	void Clear();
	// Join with parent container. Properties existing in both containers is untouched
	void Join(const FPropertyMap<TKey>&);

	// Replace value at the specified key. Do not delete the supplied value
	void SetValue(LKeyCRef Key, const LValueType&);
	// Replace value at the specified key with a property. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetProperty(LKeyCRef Key, FProperty*);
	// Replace value at the specified key with a property. A copy will be made of the supplied property
	void SetProperty(LKeyCRef Key, const FProperty&);
	// Replace value at the specified key with a sub-map. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetMap(LKeyCRef Key, FPropertyMap*);
	// Replace value at the specified key with a sub-map. A copy will be made of the supplied container
	void SetMap(LKeyCRef Key, const FPropertyMap&);
	// Replace value at the specified key with an array. The ownership of the supplied pointer is transferred to this class so remember to never delete the pointer
	void SetArray(LKeyCRef Key, LValueType*, int nArrayLength);

	// Remove value at the specified key
	bool Remove(LKeyCRef Key);
	// Removes all values that are sub-maps
	void RemoveAllMapValues();
	// Remove property
	LValueIterator Remove(const LValueIterator& It);

	// Returns a pointer to the specified value or nullptr if not found
	LValueType* GetValue(LKeyCRef Key);
	// Returns a const reference to the specified value or nullptr if not found
	const LValueType* GetValue(LKeyCRef Key) const;
	// Returns a reference to the specified property. If not existing a new property will be created
	FProperty& GetProperty(LKeyCRef Key);
	// Returns a const reference to the specified property
	const FProperty& GetProperty(LKeyCRef Key) const;
	// Returns a reference to the specified container. If not existing a new container will be created
	FPropertyMap& GetMap(LKeyCRef Key);
	// Returns a const reference to the specified container or an empty container if not found
	const FPropertyMap& GetMap(LKeyCRef Key) const;
	// Returns a pointer to the container at the specified path (ROOT:FOO:BAR) or inserts empty containers if not found
	FPropertyMap& GetMapFromPath(LKeyCRef Path);
	// Returns a const reference to the container at the specified path (ROOT:FOO:BAR) or an empty container if not found
	const FPropertyMap& GetMapFromPath(LKeyCRef Path) const;
	// Returns a read-write iterator
	LValueIterator GetIterator() { return m_Values.GetIterator(); }
	// Returns a read-only iterator
	LConstValueIterator GetIterator() const { return m_Values.GetIterator(); }
	// Get a property value in a string format and returns true on success
	bool GetValueAsString(LKeyCRef Key, FString& rValue) const;
	// Returns the number of values
	int GetNumValues() const { return m_Values.GetNum(); }

	// Returns true if the number of properties and subcontainer are zero
	bool IsEmpty() const { return m_Values.IsEmpty(); }
	// Returns true if the specified key is used
	bool IsKeyUsed(LKeyCRef Key) const { return m_Values.Find(Key).IsValid(); }
	// Returns true if the specified key is a property
	bool IsProperty(LKeyCRef Key) const;
	// Returns true if the specified key is a container
	bool IsMap(LKeyCRef Key) const;
	// Returns true if the specified key is an array
	bool IsArray(LKeyCRef Key) const;

	// Set a property value
	template <typename TValue> void SetPropertyValue(LKeyCRef Key, const TValue& rValue);
	// Get a property value and returns true on success
	template <typename TValue> bool GetPropertyValue(LKeyCRef Key, TValue& rValue) const;
	// Get a property value and returns true on success. If failed the supplied default value will be put into rValue
	template <typename TValue> bool GetPropertyValue(LKeyCRef Key, TValue& rValue, const TValue& DefaultValue) const;
	// Returns a property value, if not found an assertion will be triggered
	template <typename TValue> TValue ReturnPropertyValue(LKeyCRef Key) const;
	// Returns a property value, if not found the supplied default value will be returned
	template <typename TValue> TValue ReturnPropertyValue(LKeyCRef Key, const TValue& DefaultValue) const;
	// This assumes that all array values are of the same type
	template <typename TValue> bool GetArrayValues(LKeyCRef Key, FArray<TValue>& rArrayValues) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TValue> bool ParseFlags(LKeyCRef Key, const char* const* ppTbl, TValue& rValue, int BaseBit = 0) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TEnum> bool ParseFlags(LKeyCRef Key, const char* const* ppTbl, FFlagField<TEnum>& rFlagField, int BaseBit = 0) const;
	//// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	//template <typename TValue> TValue ParseFlags(LKeyCRef Key, const char* const* ppTbl, TValue DefaultFlags, int BaseBit = 0) const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TEnum> TEnum ParseEnum(LKeyCRef Key, const char* const* ppTbl, TEnum Default, int Base = 0) const;

	// Copies the content of another property tree
	void operator = (const FPropertyMap<TKey>&);
	// Moves the content from another property tree
	void operator = (FPropertyMap<TKey>&&) noexcept;
	// Equality comparison
	bool operator == (const FPropertyMap<TKey>& Other) const { return m_Values == Other.m_Values; }
	// Inequality comparison
	bool operator != (const FPropertyMap<TKey>& Other) const { return m_Values != Other.m_Values; }

	// Compatibility with range-based for loops in C++11
	LValueIterator begin() { return m_Values.begin(); }
	LValueIterator end() { return m_Values.end(); }
	LConstValueIterator begin() const { return m_Values.begin(); }
	LConstValueIterator end() const { return m_Values.end(); }

private:
	LMapType m_Values;
};

// Type definitions
using FPropertyMapHashKey = FPropertyMap<FHashKey>;
using FPropertyMapStringKey = FPropertyMap<FStringKeyUpper>;

// ----------------------------------------------------------------
// Function:	FPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>::FPropertyMap()
{
}

// ----------------------------------------------------------------
// Function:	FPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>::FPropertyMap(const FPropertyMap<TKey>& Other)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>::FPropertyMap(FPropertyMap<TKey>&& rOther) noexcept : m_Values(FMove(rOther.m_Values))
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>::~FPropertyMap()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::Clear()
{
	for (auto It = GetIterator(); It.IsValid(); ++It)
		It->Delete();

	m_Values.Clear();
}

// ----------------------------------------------------------------
// Function:	Join
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::Join(const FPropertyMap<TKey>& Parent)
{
	for (auto ParentIt = Parent.GetIterator(); ParentIt.IsValid(); ++ParentIt)
	{
		auto Key = ParentIt.GetKey();
		auto pChildValue = GetValue(Key);

		if (pChildValue == nullptr)
			SetValue(Key, ParentIt->Clone());
		else if (ParentIt->IsMap() && pChildValue->IsMap())
			pChildValue->GetMap().Join(ParentIt->GetMap());
	}
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetValue(LKeyCRef Key, const LValueType& Value)
{
	auto It = m_Values.Find(Key);

	if (It.IsValid())
	{
		It->Delete();
		*It = Value;
	}
	else
		m_Values[Key] = Value;
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetProperty(LKeyCRef Key, FProperty* pProperty)
{
	auto It = m_Values.Find(Key);

	if (It.IsValid())
	{
		It->Delete();
		*It = LValueType(pProperty);
	}
	else
		m_Values[Key] = LValueType(pProperty);
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetProperty(LKeyCRef Key, const FProperty& Property)
{
	SetProperty(Key, new FProperty(Property));
}

// ----------------------------------------------------------------
// Function:	SetMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetMap(LKeyCRef Key, FPropertyMap* pMap)
{
	auto It = m_Values.Find(Key);

	if (It.IsValid())
	{
		It->Delete();
		*It = LValueType(pMap);
	}
	else
		m_Values[Key] = LValueType(pMap);
}

// ----------------------------------------------------------------
// Function:	SetMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetMap(LKeyCRef Key, const FPropertyMap& Map)
{
	SetMap(Key, new FPropertyMap<TKey>(Map));
}

// ----------------------------------------------------------------
// Function:	SetArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::SetArray(LKeyCRef Key, LValueType* pArray, int nArrayLength)
{
	auto It = m_Values.Find(Key);

	if (It.IsValid())
	{
		It->Delete();
		*It = LValueType(pArray, nArrayLength);
	}
	else
		m_Values[Key] = LValueType(pArray, nArrayLength);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMap<TKey>::Remove(LKeyCRef Key)
{
	auto It = m_Values.Find(Key);

	if (It.IsValid())
	{
		Remove(It);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	RemoveAllMapValues
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::RemoveAllMapValues()
{
	for (auto It = GetIterator(); It.IsValid();)
	{
		if (It->IsMap())
			It = Remove(It);
		else
			++It;
	}
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
typename FPropertyMap<TKey>::LValueIterator FPropertyMap<TKey>::Remove(const LValueIterator& It)
{
	if (It.IsValid())
	{
		It->Delete();
		return m_Values.Remove(It);
	}
	else
		return LValueIterator();
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMapValue<TKey>* FPropertyMap<TKey>::GetValue(LKeyCRef Key)
{
	auto It = m_Values.Find(Key);
	if (It.IsValid())
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyMapValue<TKey>* FPropertyMap<TKey>::GetValue(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	if (It.IsValid())
		return &*It;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FProperty& FPropertyMap<TKey>::GetProperty(LKeyCRef Key)
{
	auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty())
		return It->GetProperty();

	FProperty* pEmptyProperty = new FProperty;
	SetProperty(Key, pEmptyProperty);
	return *pEmptyProperty;
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
const FProperty& FPropertyMap<TKey>::GetProperty(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty())
		return It->GetProperty();

	static FProperty EmptyProperty;
	return EmptyProperty;
}

// ----------------------------------------------------------------
// Function:	GetMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>& FPropertyMap<TKey>::GetMap(LKeyCRef Key)
{
	auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsMap())
		return It->GetMap();

	FPropertyMap<TKey>* pEmpty = new FPropertyMap<TKey>;
	SetMap(Key, pEmpty);
	return *pEmpty;
}

// ----------------------------------------------------------------
// Function:	GetMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyMap<TKey>& FPropertyMap<TKey>::GetMap(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsMap())
		return It->GetMap();

	static FPropertyMap<TKey> Empty;
	return Empty;
}

// ----------------------------------------------------------------
// Function:	GetMapFromPath
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
FPropertyMap<TKey>& FPropertyMap<TKey>::GetMapFromPath(LKeyCRef Path)
{
	int iSeparator = Path.Find(':');
	if (iSeparator >= 0)
		return GetMap(Path.GetSubstring(0, iSeparator)).GetMapFromPath(Path.GetSubstring(iSeparator + 1));
	else
		return GetMap(Path);
}

// ----------------------------------------------------------------
// Function:	GetMapFromPath
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
const FPropertyMap<TKey>& FPropertyMap<TKey>::GetMapFromPath(LKeyCRef Path) const
{
	int iSeparator = Path.Find(':');
	if (iSeparator >= 0)
		return GetMap(Path.GetSubstring(0, iSeparator)).GetMapFromPath(Path.GetSubstring(iSeparator + 1));
	else
		return GetMap(Path);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::operator = (const FPropertyMap<TKey>& Other)
{
	if (this != &Other)
	{
		Clear();

		for (auto It = Other.GetIterator(); It.IsValid(); ++It)
			SetValue(It.GetKey(), It->Clone());
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
void FPropertyMap<TKey>::operator = (FPropertyMap<TKey>&& rOther) noexcept
{
	if (this != &rOther)
	{
		Clear();
		m_Values = FMove(rOther.m_Values);
	}
}

// ----------------------------------------------------------------
// Function:	IsMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMap<TKey>::IsMap(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	return It.IsValid() && It->IsMap();
}

// ----------------------------------------------------------------
// Function:	IsProperty
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMap<TKey>::IsProperty(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	return It.IsValid() && It->IsProperty();
}

// ----------------------------------------------------------------
// Function:	IsArray
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMap<TKey>::IsArray(LKeyCRef Key) const
{
	const auto It = m_Values.Find(Key);
	return It.IsValid() && It->IsArray();
}

// ----------------------------------------------------------------
// Function:	GetValueAsString
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
bool FPropertyMap<TKey>::GetValueAsString(LKeyCRef Key, FString& rValue) const
{
	const auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty())
		return It->GetProperty().GetValueAsString(rValue);
	return false;
}

// ----------------------------------------------------------------
// Function:	SetPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
void FPropertyMap<TKey>::SetPropertyValue(LKeyCRef Key, const TValue& rValue)
{
	FProperty* pProperty = new FProperty;
	pProperty->SetValue(rValue);
	SetProperty(Key, pProperty);
}

// ----------------------------------------------------------------
// Function:	GetPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyMap<TKey>::GetPropertyValue(LKeyCRef Key, TValue& rValue) const
{
	auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty())
		return It->GetProperty().GetValue(rValue);
	return false;
}

// ----------------------------------------------------------------
// Function:	GetPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyMap<TKey>::GetPropertyValue(LKeyCRef Key, TValue& rValue, const TValue& DefaultValue) const
{
	auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty() && It->GetProperty().GetValue(rValue))
		return true;

	rValue = DefaultValue;
	return false;
}

// ----------------------------------------------------------------
// Function:	ReturnPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
TValue FPropertyMap<TKey>::ReturnPropertyValue(LKeyCRef Key) const
{
	TValue Value;

	const auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	F_ASSERT_MSG(false, "FPropertyMap::GetPropertyValue failed. The specified key was not found.");
	return TValue();
}

// ----------------------------------------------------------------
// Function:	ReturnPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
TValue FPropertyMap<TKey>::ReturnPropertyValue(LKeyCRef Key, const TValue& DefaultValue) const
{
	TValue Value;

	const auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsProperty() && It->GetProperty().GetValue(Value))
		return Value;

	return DefaultValue;
}

// ----------------------------------------------------------------
// Function:	GetArrayValues
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyMap<TKey>::GetArrayValues(LKeyCRef Key, FArray<TValue>& rArrayValues) const
{
	rArrayValues.Clear();

	auto It = m_Values.Find(Key);
	if (It.IsValid() && It->IsArray())
	{
		const auto pArray = It->GetArray();
		const auto nArrayLength = It->GetArrayLength();

		rArrayValues.SetNum(nArrayLength);

		for (int i = 0; i < nArrayLength; i++)
		{
			if (!pArray[i].GetProperty().GetValue(rArrayValues[i]))
				return false;
		}

		return true;
	}
	return false;

}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TValue>
bool FPropertyMap<TKey>::ParseFlags(LKeyCRef Key, const char* const* ppTbl, TValue& rValue, int BaseBit) const
{
	FString Str;
	FString FlagStr;

	if (!GetPropertyValue(Key, Str))
		return false;

	return Str.ParseFlags(rValue, ppTbl, BaseBit);
}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TEnum>
bool FPropertyMap<TKey>::ParseFlags(LKeyCRef Key, const char* const* ppTbl, FFlagField<TEnum>& rFlagField, int BaseBit) const
{
	uint64 Flags = rFlagField.GetValue();
	bool bResult = ParseFlags(Key, ppTbl, Flags, BaseBit);
	rFlagField = TEnum(Flags);
	return bResult;
}

//// ----------------------------------------------------------------
//// Function:	ParseFlags
//// Description:	N/A
//// ----------------------------------------------------------------
//template <typename TKey>
//template <typename TValue>
//TValue FPropertyMap<TKey>::ParseFlags(LKeyCRef Key, const char* const* ppTbl, TValue DefaultFlags, int BaseBit) const
//{
//	TValue Value = DefaultFlags;
//	ParseFlags(Key, Value, ppTbl, BaseBit);
//	return Value;
//}

// ----------------------------------------------------------------
// Function:	ParseEnum
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey>
template <typename TEnum>
TEnum FPropertyMap<TKey>::ParseEnum(LKeyCRef Key, const char* const* ppTbl, TEnum Default, int Base) const
{
	FString Str;

	if (!GetPropertyValue(Key, Str))
		return Default;

	return Str.ParseEnum<TEnum>(ppTbl, Base);
}
