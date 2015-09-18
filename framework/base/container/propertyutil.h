// ----------------------------------------------------------------
// File: propertyutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/file.h>
#include <framework/base/stream/stream.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/stream/filesystem.h>
#include <framework/base/container/path.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/propertytree.h>
#include <framework/base/math/rect.h>
#include <framework/base/math/margin.h>

// ----------------------------------------------------------------
// Class:		FPropertyUtil
// Description:	Registry I/O, utility functions
// ----------------------------------------------------------------
class FPropertyUtil
{
	enum LToken
	{
		T_CURLYBRACKET_BEGIN	= F_BIT(0),
		T_CURLYBRACKET_END		= F_BIT(1),
		T_ARRAY_BEGIN			= F_BIT(2),
		T_ARRAY_END				= F_BIT(3),
		T_ASSIGN_OPERATOR		= F_BIT(4),
		T_IDENTIFIER			= F_BIT(5),
		T_DATATYPE				= F_BIT(6),
		T_VALUE					= F_BIT(7),
		T_STRUCT				= F_BIT(8),
		T_JOIN					= F_BIT(9),
		T_UNASSIGNED			= F_BIT(10)
	};

	struct LLoadContext
	{
		// Path to file. Needed for 'join' command to work with relative paths
		FString m_Path;
	};

	// Poor mans scanner
	class LScanner
	{
	public:
		LScanner() : m_iChar(0), m_LineNumber(0) { }

		bool ParseNext(FInputStream&);
		bool ParseNextLine(FInputStream&);
		LToken IdentifyToken(bool bINIFile) const;

		int GetLineNumber() const { return m_LineNumber; }
		const FString& GetOutput() const { return m_Output; }
		const FString& GetOutputPrev() const { return m_OutputPrev; }

	private:
		FString m_Line;
		FString m_Output;
		FString m_OutputPrev;
		int m_iChar;
		int m_LineNumber;
	};

public:
	FPropertyUtil();
	~FPropertyUtil();

	// Convert string keys to hash keys
	static void ConvertStringToHashKey(const FPropertyTreeStringKey& In, FPropertyTreeHashKey& rOut);
	// Convert hash keys to string keys
	static void ConvertHashToStringKey(const FPropertyTreeHashKey& In, FPropertyTreeStringKey& rOut);

	// Read INI configuration files
	static bool ReadINI(const FString& Filename, FPropertyTreeStringKey&);
	// Write INI configuration files
	static bool WriteINI(const FString& Filename, const FPropertyTreeStringKey&);

	// Read binary property tree
	static bool ReadBinary(FInputStream&, FPropertyTreeHashKey&);
	// Write binary property tree
	static bool WriteBinary(FOutputStream&, const FPropertyTreeHashKey&);

	// Read text property tree
	template <typename T> static bool ReadText(const FString& Filename, FPropertyTree<T>&, LLoadContext* pContext = nullptr);
	// Write text property tree
	template <typename T> static bool WriteText(const FString& Filename, const FPropertyTree<T>&, int Indentation = 0);

	// Parse a rect property
	template <typename T, typename T2> static FRect<T2> ParseRect(const FPropertyTree<T>&, const T& Key, const FRect<T2>& Default);
	// Parse a margin property
	template <typename T, typename T2> static FMargin<T2> ParseMargin(const FPropertyTree<T>&, const T& Key, const FMargin<T2>& Default);

	// Gets a value from the property tree if it exists, otherwise the default value is set in the property tree and returned
	template <typename T, typename T2> static T2 GetAndSetValue(FPropertyTree<T>&, const T& Key, const T2& DefaultValue);

private:
	// Helper functions for read/write to text files
	template <typename T> static bool WriteText(FOutputStream&, const FPropertyTree<T>&, int Indentation);
	template <typename T> static bool DoJoin(const FArray<FPropertyTree<T>*>& Stack, const FString& Key);
	template <typename T> static bool DoJoinFile(FPropertyTree<T>&, const FString& Filename, LLoadContext* pContext);

	// Generic helper functions
	static void WriteNewLine(FOutputStream&, int Indentation = 0);
	static void ReportError(FInputStream&, const FString&, int LineNumber);

	static uint32 ms_SequentialKey;
};

#include "propertyutil.inl"
