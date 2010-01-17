// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: string.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STRING
#define FRAMEWORK_STRING

#include "array.h"

namespace NFramework
{
	class CStaticString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CString
	// Description: String class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CString
	{
	public:
		// Creates a zero-length string
		CString();
		// Creates a string from a null terminated char array
		CString(const char *pString);
		// Creates a copy of another string
		CString(const CString &String);
		// Creates a copy of another string
		CString(const CStaticString &String);
		// Deallocates memory
		~CString();

		// Remove heading and trailing spaces/tabs
		void Trim();
		// Set zero-length string
		void Clear();
		// Inserts a char at the specified index
		void InsertAt(int Index, int Char);
		// Removes the char at the specified index
		void RemoveAt(int Index);
		// Removes the last char
		void PopBack();
		// Format string using printf syntax
		const CString& Format(const char *pFormat, ...);

		// Find the specified char, returns -1 if not found
		int Find(char Char, int Start = 0) const;
		// Find the specified substring, returns -1 if not found
		int Find(const CString &String, int Start = 0) const;
		// Find the specified char beginning from the end, returns -1 if not found
		int FindReverse(char Char, int Start = -1) const;
		// Replace the specified substring with a new one
		bool Replace(const CString &Replace, const CString &With);
		// Split string into multiple substrings separated by a char
		void Split(TArray<CString> &SubStrings, char Seperator = ' ') const;
		// Removes all occurrences of a specified char
		void RemoveAll(char Char);
		// Convert string to lowercase
		void ToLowerCase();
		// Convert string to uppercase
		void ToUpperCase();

		// Ensures no reallocation occurs for any size less than the specified
		void Reserve(int Size);
		// Set string length
		void SetLength(int Size);

		// Parse string as an integer
		int GetInt() const;
		// Parse string as a float
		fp32 GetFloat() const;
		// Parse string as a boolean
		bool GetBool() const;
		// Returns a lowercase copy of the string
		CString GetLowerCase() const;
		// Returns a uppercase copy of the string
		CString GetUpperCase() const;
		// Returns the substring [iStart, iEnd)
		CString GetSubString(int iStart, int iEnd = -1) const;

		// Returns true if this string begins with the specified substring 
		bool BeginsWith(const CString &String) const;
		// Returns true if the string is empty otherwise false
		bool IsEmpty() const;
		// Returns false if the string is empty otherwise true
		bool IsNotEmpty() const;
		// Return true if the specified index is valid
		bool IsValidIndex(int Index) const;

		// Operators
		void			operator = (const CString &);
		bool			operator == (const char *) 											const;
		bool			operator == (const CString &) 										const;
		bool			operator != (const CString &) 										const;
		bool			operator < (const CString &) 										const;
		bool			operator > (const CString &) 										const;
		char			operator [] (int)													const;
		void 			operator += (char);
		void 			operator += (const CString &);
		char&			operator [] (int);
		CString			operator + (char)													const;
		CString			operator + (const CString &)										const;
		friend CString	operator + (const char *pString1, const CString &String2)					{ return CString(pString1) + String2; }

		F_FORCEINLINE char&			GetFirst()														{ return m_Array.GetFirst(); }
		F_FORCEINLINE char&			GetLast()														{ return m_Array[GetLength()-1]; }
		F_FORCEINLINE const char&	GetFirst()												const	{ return m_Array.GetFirst(); }
		F_FORCEINLINE const char&	GetLast()												const	{ return m_Array[GetLength()-1]; }
		F_FORCEINLINE int			GetLength()												const	{ return m_Array.GetSize()-1; }
		F_FORCEINLINE const char*	GetPtr()												const	{ return m_Array.GetPtr(); }
		F_FORCEINLINE char*			GetPtr()														{ return m_Array.GetPtr(); }

	protected:
		TInplaceArray<char, 32, true> m_Array;
	};
}

#endif
