// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertykey.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/hash.h>
#include <framework/base/adt/string.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FHashKey
// Description: uint32 wrapper
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FHashKey
{
public:
	FHashKey() { }
	FHashKey(uint32 Key) : m_Key(Key) { }
	FHashKey(const char* pKey) { m_Key = FHash32(FString(pKey).GetUpperCase()); }
	FHashKey(const FString& Key) { m_Key = FHash32(Key.GetUpperCase()); }

	operator uint32 () { return m_Key; }
	operator const uint32 () const { return m_Key; }
	void operator = (const FHashKey& Other) { m_Key = Other.m_Key; }
	bool operator < (const FHashKey& Other) const { return m_Key < Other.m_Key; }
	bool operator == (const FHashKey& Other) const{ return m_Key == Other.m_Key; }

	static FHashKey GenerateSequential(int Index) { return FHashKey(Index); }

private:
	uint32 m_Key;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStringKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStringKey : public FStringUpper
{
public:
	FStringKey() { }
	FStringKey(const char* pString) : FStringUpper(pString) { }
	FStringKey(const FString& String) : FStringUpper(String) { }
	FStringKey(const FStaticString& String) : FStringUpper(String) { }

	static FStringKey GenerateSequential(int Index)
	{
		return FStringFormat("%.8i", Index++);
	}
};
