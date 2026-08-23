// ----------------------------------------------------------------
// File: stringview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FString;
class FStaticString;

// ----------------------------------------------------------------
// Class:		FStringView
// Description:	Non-owning view over a string
// ----------------------------------------------------------------
class FStringView
{
public:
	// Constructs an empty view
	FStringView();
	// Constructs a view from a null terminated char array
	FStringView(const char* pString);
	// Constructs a view from a char array with a specified length
	FStringView(const char* pString, int Length);
	// Constructs a view from FString
	FStringView(const FString& String);
	// Constructs a view from FStaticString
	FStringView(const FStaticString& String);
	// Deleted null pointer constructor
	FStringView(decltype(nullptr)) = delete;

	// Returns a subview [iStart, iStart+Length)
	FStringView Slice(int iStart, int Length) const;
	// Returns a subview from iStart to end
	FStringView SliceFrom(int iStart) const;
	// Returns a subview of the first Length characters
	FStringView SliceFirst(int Length) const;
	// Returns a subview of the last Length characters
	FStringView SliceLast(int Length) const;

	// Find the specified substring, returns F_STRING_INVALID_POSITION if not found
	int Find(FStringView String, int iStart = 0) const;
	// Find the specified substring ignoring casing, returns F_STRING_INVALID_POSITION if not found
	int FindCaseInsensitive(FStringView String, int iStart = 0) const;
	// Find the specified char, returns F_STRING_INVALID_POSITION if not found
	int Find(char Char, int iStart = 0) const;
	// Find the specified char beginning from the end, returns F_STRING_INVALID_POSITION if not found. Start -1 means starting from the end
	int FindReverse(char Char, int iStart = -1) const;

	// Returns an integral value indicating the relationship between the strings where 0 mean equal
	int Compare(FStringView Other) const;
	// Returns an integral value indicating the relationship between the strings where 0 mean equal
	int CompareCaseInsensitive(FStringView Other) const;
	// Returns an owning string copy
	FString ToString() const;

	// Returns the first character in the view
	const char& GetFirst() const;
	// Returns the last character in the view
	const char& GetLast() const;
	// Returns the pointer to the content. The content is not necessarily null terminated
	constexpr const char* GetPtr() const { return m_pString; }
	// Returns the number of characters in the view
	constexpr int GetLength() const { return m_Length; }
	// Returns true if the view is empty
	F_INLINE constexpr bool IsEmpty() const { return m_Length == 0; }
	// Returns true if the view is non-empty
	F_INLINE constexpr bool IsNonEmpty() const { return m_Length > 0; }
	// Returns true if the specified index is valid
	F_INLINE constexpr bool IsValidIndex(int iIndex) const { return iIndex >= 0 && iIndex < m_Length; }

	// Standard begin iterator
	F_INLINE constexpr const char* begin() const noexcept { return GetPtr(); }
	// Standard end iterator
	F_INLINE constexpr const char* end() const noexcept { return GetPtr() + GetLength(); }

	// Accesses an individual character
	const char& operator [] (int iIndex) const;

	// Returns true if the two string views are equal
	friend bool operator == (FStringView A, FStringView B);
	// Returns true if the two string views are non-equal
	friend bool operator != (FStringView A, FStringView B);
	// Returns true if the first character that does not match has a lesser value than the argument
	friend bool operator < (FStringView A, FStringView B);
	// Returns true if the first character that does not match has a greater value than the argument
	friend bool operator > (FStringView A, FStringView B);

private:
	const char* m_pString;
	int m_Length;
};
