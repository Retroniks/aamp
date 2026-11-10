// ----------------------------------------------------------------
// File: songsortkey.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/stringtools.h>

// ----------------------------------------------------------------
// Struct:		ASongSortKey
// Description:	N/A
// ----------------------------------------------------------------
struct ASongSortKey
{
	ASongSortKey(uint32 iSong, const char* pName, const char* pExtension);
	~ASongSortKey() = default;

	// Pack the first characters that fit in the type, first character in the highest byte
	template<typename T> static T PackLowerCase(const char* pText);
	// Check if the key sorts before the other key, by extension then name then song index
	static bool Compare(const ASongSortKey& a, const ASongSortKey& b, void* pContext);

	uint64 m_NamePrefix = 0;
	const char* m_pName = nullptr;
	uint32 m_Extension = 0;
	uint32 m_iSong = 0;
};

// ----------------------------------------------------------------
// Function:	ASongSortKey
// Description:	N/A
// ----------------------------------------------------------------
inline ASongSortKey::ASongSortKey(uint32 iSong, const char* pName, const char* pExtension)
	: m_NamePrefix(PackLowerCase<uint64>(pName))
	, m_pName(pName)
	, m_iSong(iSong)
{
	if (pExtension != nullptr)
		m_Extension = PackLowerCase<uint32>(pExtension);
}

// ----------------------------------------------------------------
// Function:	PackLowerCase
// Description:	N/A
// ----------------------------------------------------------------
template<typename T>
inline T ASongSortKey::PackLowerCase(const char* pText)
{
	T Packed = 0;
	for (size_t i = 0; i < sizeof(T); i++)
	{
		Packed <<= 8;
		if (*pText != 0)
			Packed |= T(uint8(FStringTools::ToLower(*pText++)));
	}

	return Packed;
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
inline bool ASongSortKey::Compare(const ASongSortKey& a, const ASongSortKey& b, void*)
{
	if (a.m_Extension != b.m_Extension)
		return a.m_Extension < b.m_Extension;
	if (a.m_NamePrefix != b.m_NamePrefix)
		return a.m_NamePrefix < b.m_NamePrefix;

	const bool bLongName = (a.m_NamePrefix & 0xFF) != 0;
	if (bLongName)
	{
		const int Result = FStringTools::CompareCaseInsensitive(a.m_pName + 8, b.m_pName + 8);
		if (Result != 0)
			return Result < 0;
	}

	return a.m_iSong < b.m_iSong;
}
