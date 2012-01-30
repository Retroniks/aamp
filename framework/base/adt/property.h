// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: property.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/hash.h>
#include <framework/base/adt/map.h>
#include <framework/base/adt/string.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/mat4.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FHashKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FHashKey
{
public:
	F_FORCEINLINE FHashKey()										{ }
	F_FORCEINLINE FHashKey(uint32 Key) : m_Key(Key)					{ }
	F_FORCEINLINE FHashKey(const char* pKey)						{ m_Key = FHash32(FString(pKey).GetUpperCase()); }
	F_FORCEINLINE FHashKey(const FString& Key)						{ m_Key = FHash32(Key.GetUpperCase()); }

	F_FORCEINLINE operator int ()									{ return m_Key; }
	F_FORCEINLINE operator int () const								{ return m_Key; }
	F_FORCEINLINE void operator = (const FHashKey& Other)			{ m_Key = Other.m_Key; }
	F_FORCEINLINE bool operator < (const FHashKey& Other) const		{ return m_Key < Other.m_Key; }
	F_FORCEINLINE bool operator == (const FHashKey& Other) const	{ return m_Key == Other.m_Key; }

private:
	uint32 m_Key;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FProperty
// Description: Variant property container
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FProperty
{
public:
	enum LType
	{
		T_UNASSIGNED,
		T_BOOL,
		T_INT32,
		T_FLOAT32,
		T_VEC2,
		T_VEC3,
		T_VEC4,
		T_MAT4,
		T_STRING,
		T_MAX_TYPES
	};

public:
	FProperty();
	FProperty(const FProperty&);
	~FProperty();

	// Deallocates any memory and set type to T_UNASSIGNED
	void Clear();

	// Set value
	void SetValue(bool bValue);
	void SetValue(int32 Value);
	void SetValue(fp32 Value);
	void SetValue(const vec2& Value);
	void SetValue(const vec3& Value);
	void SetValue(const vec4& Value);
	void SetValue(const FMatrix4& Value);
	void SetValue(const ivec2& Value);
	void SetValue(const ivec3& Value);
	void SetValue(const ivec4& Value);
	void SetValue(const char* pValue);
	void SetValue(const FString& Value);
	bool SetValue(LType, const FString&);

	// Get value
	bool GetValue(bool& rValue) const;
	bool GetValue(int8& rValue) const;
	bool GetValue(int16& rValue) const;
	bool GetValue(int32& rValue) const;
	bool GetValue(fp32& rValue) const;
	bool GetValue(vec2& rValue) const;
	bool GetValue(vec3& rValue) const;
	bool GetValue(vec4& rValue) const;
	bool GetValue(FMatrix4& rValue) const;
	bool GetValue(ivec2& rValue) const;
	bool GetValue(ivec3& rValue) const;
	bool GetValue(ivec4& rValue) const;
	bool GetValue(const char *&rValue) const;
	bool GetValue(FString& rValue) const;

	// Return type as a string
	const char* GetTypeAsString() const;
	// Return value as a string ("int", "float" etc)
	bool GetValueAsString(FString& rValue) const;
	// Returns the current type
	LType GetType() const { return LType(m_Type); }
	// Returns true if the current type is the specified type
	bool IsType(LType Type)	const { return m_Type == Type; }
	// Convert a string type to type enum
	static LType GetTypeFromString(const FString&);

	// Operators
	void operator = (const FProperty&);
	bool operator == (const FProperty&) const;
	bool operator != (const FProperty&) const;

public:
	union
	{
		bool	m_Value_Bool;
		int32	m_Value_Int;
		fp32	m_Value_Float;
		fp32	m_Value_Vec2[2];
		fp32	m_Value_Vec3[3];
		fp32	m_Value_Vec4[4];
		fp32	m_Value_Mat4[16];
		char*	m_Value_pString;
	};

	LType m_Type : 8;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRegistry
// Description: Container with keys and values
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey = FHashKey>
class FRegistry
{
public:
	typedef const TKey& KeyCRef;
	typedef typename FMap<TKey, FProperty*>::LIterator LPropertyIterator;
	typedef typename FMap<TKey, FProperty*>::LConstIterator LConstPropertyIterator;
	typedef typename FMap<TKey, FRegistry*>::LIterator LContainerIterator;
	typedef typename FMap<TKey, FRegistry*>::LConstIterator LConstContainerIterator;

public:
	FRegistry();
	FRegistry(const FRegistry<TKey> &);
	~FRegistry();

	// Clear
	void Clear();
	// Replace property at the specified key
	void SetProperty(KeyCRef Key, FProperty*);
	// Replace property at the specified key
	void SetProperty(KeyCRef Key, const FProperty&);
	// Replace node at the specified key
	void SetContainer(KeyCRef Key, FRegistry*);
	// Replace node at the specified key
	void SetContainer(KeyCRef Key, const FRegistry&);
	// Remove property
	void RemoveProperty(KeyCRef Key);
	// Remove container
	void RemoveContainer(KeyCRef Key);
	// Removes all container
	void RemoveAllContainers();
	// Merge with other
	void Join(const FRegistry<TKey> &);

	// Returns true if the specified property is used
	bool IsPropertyKeyUsed(KeyCRef Key) const;
	// Returns true if the specified container is used
	bool IsContainerKeyUsed(KeyCRef Key) const;

	// Returns a reference to the specified property. If not existing a new property will be created
	FProperty& GetProperty(KeyCRef Key);
	// Returns a const reference to the specified property
	const FProperty& GetProperty(KeyCRef Key) const;
	// Returns a reference to the specified container. If not existing a new container will be created
	FRegistry& GetContainer(KeyCRef Key);
	// Returns a const reference to the specified container
	const FRegistry& GetContainer(KeyCRef Key) const;

	LPropertyIterator GetPropertyIterator() { return m_Properties.GetIterator(); }
	LConstPropertyIterator GetPropertyIterator() const { return m_Properties.GetIterator(); }
	LContainerIterator GetContainerIterator() { return m_Containers.GetIterator(); }
	LConstContainerIterator GetContainerIterator() const { return m_Containers.GetIterator(); }

	int GetNumProperties() const { return m_Properties.GetSize(); }
	int GetNumContainers() const { return m_Containers.GetSize(); }
	bool IsEmpty() const { return m_Properties.IsEmpty() && m_Containers.IsEmpty(); }

	template <typename TValue> void SetValue(KeyCRef Key, const TValue& rValue);
	template <typename TValue> bool GetValue(KeyCRef Key, TValue& rValue) const;
	template <typename TValue> bool GetValue(KeyCRef Key, TValue& rValue, const TValue& DefaultValue) const;
	template <typename TValue> bool ParseFlags(KeyCRef Key, TValue& rValue, const char** ppTbl, int BaseBit = 0) const;

	template <typename TValue> TValue GetValue(KeyCRef Key) const;
	template <typename TValue> TValue GetValue(KeyCRef Key, const TValue& DefaultValue) const;

	bool GetValueAsString(KeyCRef Key, FString& rValue)	const;

	void operator = (const FRegistry<TKey> &);

private:
	FMap<TKey, FProperty*> m_Properties;
	FMap<TKey, FRegistry*> m_Containers;
};

// ----------------------------------------------------------------
// Type definitions
typedef FStringUpper FStringKey;
typedef FRegistry<FStringKey> FRegistryStr;

// ----------------------------------------------------------------
// Function definitions

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRegistry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
FRegistry<TKey>::FRegistry()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRegistry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
FRegistry<TKey>::FRegistry(const FRegistry<TKey> &Other)
{
	*this = Other;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRegistry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
FRegistry<TKey>::~FRegistry()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
void FRegistry<TKey>::Clear()
{
	m_Properties.DeleteClear();
	m_Containers.DeleteClear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
void FRegistry<TKey>::SetProperty(KeyCRef Key, FProperty* pProperty)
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
template <typename TKey>
void FRegistry<TKey>::SetProperty(KeyCRef Key, const FProperty& Property)
{
	SetProperty(Key, FNew FProperty(Property));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
void FRegistry<TKey>::SetContainer(KeyCRef Key, FRegistry* pContainer)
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
template <typename TKey>
void FRegistry<TKey>::SetContainer(KeyCRef Key, const FRegistry& Container)
{
	SetContainer(Key, FNew FRegistry<TKey>(Container));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
void FRegistry<TKey>::RemoveProperty(KeyCRef Key)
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
template <typename TKey>
void FRegistry<TKey>::RemoveContainer(KeyCRef Key)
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
template <typename TKey>
void FRegistry<TKey>::RemoveAllContainers()
{
	m_Containers.DeleteClear();
	m_Containers.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPropertyKeyUsed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
bool FRegistry<TKey>::IsPropertyKeyUsed(KeyCRef Key) const
{
	LConstPropertyIterator It = m_Properties.Find(Key);
	return It;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsContainerKeyUsed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
bool FRegistry<TKey>::IsContainerKeyUsed(KeyCRef Key) const
{
	LConstContainerIterator It = m_Containers.Find(Key);
	return It;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
FProperty& FRegistry<TKey>::GetProperty(KeyCRef Key)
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
template <typename TKey>
const FProperty& FRegistry<TKey>::GetProperty(KeyCRef Key) const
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
template <typename TKey>
FRegistry<TKey>& FRegistry<TKey>::GetContainer(KeyCRef Key)
{
	LContainerIterator It = m_Containers.Find(Key);
	if (It)
		return **It;

	FRegistry<TKey> *pEmptyContainer = FNew FRegistry<TKey>;
	SetContainer(Key, pEmptyContainer);
	return *pEmptyContainer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
const FRegistry<TKey>& FRegistry<TKey>::GetContainer(KeyCRef Key) const
{
	LConstContainerIterator It = m_Containers.Find(Key);
	if (It)
		return **It;

	static FRegistry<TKey> EmptyContainer;
	return EmptyContainer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
void FRegistry<TKey>::operator = (const FRegistry<TKey> &Other)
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
		FRegistry<TKey>* pContainerCopy = FNew FRegistry<TKey>(**ContainerIt);
		SetContainer(ContainerIt.GetKey(), pContainerCopy);
		++ContainerIt;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
template <typename TValue>
void FRegistry<TKey>::SetValue(KeyCRef Key, const TValue& rValue)
{
	FProperty* pProperty = FNew FProperty;
	pProperty->SetValue(rValue);
	SetProperty(Key, pProperty);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
template <typename TValue>
bool FRegistry<TKey>::GetValue(KeyCRef Key, TValue& rValue) const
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
template <typename TKey>
template <typename TValue>
bool FRegistry<TKey>::GetValue(KeyCRef Key, TValue& rValue, const TValue& DefaultValue) const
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
template <typename TKey>
template <typename TValue>
TValue FRegistry<TKey>::GetValue(KeyCRef Key) const
{
	TValue Value;

	LConstPropertyIterator It = m_Properties.Find(Key);
	if (It && (*It)->GetValue(Value))
		return Value;

	F_ASSERT2(false, "FRegistry::GetValue failed. The specified key was not found.");
	return Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
template <typename TValue>
TValue FRegistry<TKey>::GetValue(KeyCRef Key, const TValue& DefaultValue) const
{
	TValue Value;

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
template <typename TKey>
template <typename TValue>
bool FRegistry<TKey>::ParseFlags(KeyCRef Key, TValue& rValue, const char** ppTbl, int BaseBit) const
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

//				if (!bFlagFound)
//					FSystem::Trace("FRegistry: Flag '%s' is not a valid flag\n", FlagStr.GetPtr());
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey>
bool FRegistry<TKey>::GetValueAsString(KeyCRef Key, FString& rValue) const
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
template <typename TKey>
void FRegistry<TKey>::Join(const FRegistry<TKey>& Other)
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
			KeyCRef Key = It.GetKey();

			if (IsContainerKeyUsed(Key))
				GetContainer(Key).Join(**It);
			else
				SetContainer(Key, FNew FRegistry<TKey>(**It));

			++It;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyBlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyBlock
{
public:
private:
};
