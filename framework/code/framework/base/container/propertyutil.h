// ----------------------------------------------------------------
// File: propertyutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/filestream.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/types/delegate.h>
#include <framework/base/container/path.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/math/rect.h>
#include <framework/base/math/margin.h>
#include <framework/base/text/scanner_propertyfile.h>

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
		// Callback invoked before reading each property file
		const FDelegate<bool(const FString&)>* m_pDependencyCallback = nullptr;
	};

public:
	FPropertyUtil();
	~FPropertyUtil();

	// Convert string keys to hash keys
	static void ConvertStringToHashKey(const FPropertyMapStringKey& In, FPropertyMapHashKey& rOut);
	// Convert hash keys to string keys
	static void ConvertHashToStringKey(const FPropertyMapHashKey& In, FPropertyMapStringKey& rOut);

	// Read INI configuration files
	static bool ParseINI(const FString& Filename, FPropertyMapStringKey&);
	// Write INI configuration files
	static bool WriteINI(const FString& Filename, const FPropertyMapStringKey&);

	// Read binary property tree
	static bool ReadBinary(FReader&, FPropertyMapHashKey&);
	// Write binary property tree
	static bool WriteBinary(FWriter&, const FPropertyMapHashKey&);

	// Read text property tree
	template <typename T> static bool ParseText(const FString& Filename, FPropertyMap<T>&, const FDelegate<bool(const FString&)>* pDependencyCallback = nullptr);
	// Write text property tree
	static bool WriteText(const FString& Filename, const FPropertyMapStringKey&, int Indentation = 0);

	// Parse a rect property
	template <typename T, typename T2> static FRect<T2> ParseRect(const FPropertyMap<T>&, const T& Key, const FRect<T2>& Default);
	// Parse a margin property
	template <typename T, typename T2> static FMargin<T2> ParseMargin(const FPropertyMap<T>&, const T& Key, const FMargin<T2>& Default);

	// Gets a value from the property tree if it exists, otherwise the default value is set in the property tree and returned
	template <typename T, typename T2> static T2 GetAndSetValue(FPropertyMap<T>&, const T& Key, const T2& DefaultValue);

private:
	template <typename T> static bool ParseTextInternal(const FString& Filename, FPropertyMap<T>&, LLoadContext* pContext);
	template <typename T> static bool Join(const FArray<FPropertyMap<T>*>& Stack, const FString& Name, bool bFile, LLoadContext* pContext);
	template <typename T> static bool ParseMap(FScanner_PropertyFile&, const FArray<FPropertyMap<T>*>, LLoadContext* pContext, bool bAllowEOF);
	template <typename T> static bool ParseValue(FScanner_PropertyFile&, const FArray<FPropertyMap<T>*>&, FPropertyMapValue<T>&, LLoadContext* pContext, bool bAllowArrayEnd);
	template <typename T> static bool ParseMapValue(FScanner_PropertyFile&, const FArray<FPropertyMap<T>*>&, FPropertyMapValue<T>&, LLoadContext* pContext);

	static bool WriteText(FWriter&, const FPropertyMapStringKey&, int Indentation);
	static void WriteTextPropertyValue(FWriter&, const FPropertyMapValue<FStringKey>&, int Indentation);
	static void WriteTextString(FWriter&, const FString&);

	static void WriteNewLine(FWriter&, int Indentation = 0);
	static void ReportError(FReader&, const FString&, int LineNumber);

	static uint32 ms_SequentialKey;
};

#include "propertyutil.inl"
