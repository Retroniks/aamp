// ----------------------------------------------------------------
// File: propertyutil.inl
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/virtualfilesystem.h>

// ----------------------------------------------------------------
// Function:	ParseText
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseText(const FString& Filename, FPropertyMap<T>& rPropertyMap, const FDelegate<bool(const FString&)>* pDependencyCallback)
{
	LLoadContext Context;
	Context.m_pDependencyCallback = pDependencyCallback;
	return ParseTextInternal(Filename, rPropertyMap, &Context);
}

// ----------------------------------------------------------------
// Function:	ParseTextInternal
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseTextInternal(const FString& Filename, FPropertyMap<T>& rPropertyMap, LLoadContext* pContext)
{
	if (pContext->m_pDependencyCallback != nullptr && !(*pContext->m_pDependencyCallback)(Filename))
		return false;

	auto Reader = FVirtualFileSystem::OpenRead(Filename);
	if (!Reader)
		return false;

	pContext->m_Path = FPath::ConstructFilename(Filename).GetDirectories();

	FScanner_PropertyFile Scanner(Reader);
	FArray<FPropertyMap<T>*> PropertyMapStack;
	PropertyMapStack.PushBack(&rPropertyMap);

	return ParseMap(Scanner, PropertyMapStack, pContext, true);
}

// ----------------------------------------------------------------
// Function:	ParseMap
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseMap(FScanner_PropertyFile& rScanner, const FArray<FPropertyMap<T>*> PropertyMapStack, LLoadContext* pContext, bool bAllowEOF)
{
	T Key;
	FString TokenString;

	FPropertyMap<T>& rPropertyMap = *PropertyMapStack.GetLast();
	rPropertyMap.Clear();

	int ExpectedTokens = FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_SEQUENTIAL | FScanner_PropertyFile::TOKEN_JOIN | FScanner_PropertyFile::TOKEN_MAP_BEGIN | FScanner_PropertyFile::TOKEN_MAP_END;
	if (bAllowEOF)
		ExpectedTokens |= FScanner_PropertyFile::TOKEN_EOF;

	while (true)
	{
		const auto Token = rScanner.ScanNext(TokenString);

		if (!(ExpectedTokens & Token))
		{
			rScanner.LogError(FStringFormat("unexpected token '%s'", TokenString.GetPtr()));
			return false;
		}

		switch (Token)
		{
		case FScanner_PropertyFile::TOKEN_STRING:
		{
			Key = TokenString;
			ExpectedTokens = FScanner_PropertyFile::TOKEN_COLON;
			break;
		}

		case FScanner_PropertyFile::TOKEN_SEQUENTIAL:
		{
			Key = T::GenerateSequential(ms_SequentialKey++);
			ExpectedTokens = FScanner_PropertyFile::TOKEN_COLON;
			break;
		}

		case FScanner_PropertyFile::TOKEN_MAP_BEGIN:
		{
			Key = T::GenerateSequential(ms_SequentialKey++);

			FPropertyMapValue<T> Value;
			if (!ParseMapValue(rScanner, PropertyMapStack, Value, pContext))
				return false;

			rPropertyMap.SetValue(Key, Value);
			ExpectedTokens = FScanner_PropertyFile::TOKEN_COMMA | FScanner_PropertyFile::TOKEN_MAP_END;
			if (bAllowEOF)
				ExpectedTokens |= FScanner_PropertyFile::TOKEN_EOF;
			break;
		}

		case FScanner_PropertyFile::TOKEN_JOIN:
		{
			if (rScanner.ScanNext(TokenString) != FScanner_PropertyFile::TOKEN_COLON)
			{
				rScanner.LogError("expected ':' after 'join'");
				return false;
			}

			auto NextToken = rScanner.ScanNext(TokenString);
			bool bJoinWithFile = false;

			if (NextToken == FScanner_PropertyFile::TOKEN_FILE)
			{
				bJoinWithFile = true;
				NextToken = rScanner.ScanNext(TokenString);
			}

			if (NextToken != FScanner_PropertyFile::TOKEN_STRING)
			{
				rScanner.LogError("expected string literal after 'join:'");
				return false;
			}

			if (!Join(PropertyMapStack, TokenString, bJoinWithFile, pContext))
			{
				rScanner.LogError(FStringFormat("'%s' was not found", TokenString.GetPtr()));
				return false;
			}

			ExpectedTokens = FScanner_PropertyFile::TOKEN_COMMA | FScanner_PropertyFile::TOKEN_MAP_END;
			if (bAllowEOF)
				ExpectedTokens |= FScanner_PropertyFile::TOKEN_EOF;
			break;
		}

		case FScanner_PropertyFile::TOKEN_COLON:
		{
			FPropertyMapValue<T> Value;
			if (!ParseValue(rScanner, PropertyMapStack, Value, pContext, false))
			{
				Value.Delete();
				return false;
			}

			rPropertyMap.SetValue(Key, Value);
			ExpectedTokens = FScanner_PropertyFile::TOKEN_COMMA | FScanner_PropertyFile::TOKEN_MAP_END;
			if (bAllowEOF)
				ExpectedTokens |= FScanner_PropertyFile::TOKEN_EOF;
			break;
		}

		case FScanner_PropertyFile::TOKEN_MAP_END:
			return true;
			break;

		case FScanner_PropertyFile::TOKEN_COMMA:
			ExpectedTokens = FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_SEQUENTIAL | FScanner_PropertyFile::TOKEN_JOIN | FScanner_PropertyFile::TOKEN_MAP_BEGIN;
			break;

		case FScanner_PropertyFile::TOKEN_EOF:
			return true;

		default:
			rScanner.LogError(FStringFormat("unexpected token '%s'", TokenString.GetPtr()));
			return false;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ParseValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseValue(FScanner_PropertyFile& rScanner, const FArray<FPropertyMap<T>*>& PropertyMapStack, FPropertyMapValue<T>& rValue, LLoadContext* pContext, bool bAllowArrayEnd)
{
	FString TokenString;
	FProperty::LType Type = FProperty::T_STRING;

	int ExpectedTokens = FScanner_PropertyFile::TOKEN_DATATYPE | FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_MAP_BEGIN | FScanner_PropertyFile::TOKEN_ARRAY_BEGIN;
	if (bAllowArrayEnd)
		ExpectedTokens |= FScanner_PropertyFile::TOKEN_ARRAY_END;

	while (true)
	{
		const auto Token = rScanner.ScanNext(TokenString);

		if (!(ExpectedTokens & Token))
		{
			rScanner.LogError(FStringFormat("unexpected token '%s'", TokenString.GetPtr()));
			return false;
		}

		switch (Token)
		{
		case FScanner_PropertyFile::TOKEN_DATATYPE:
		{
			Type = FProperty::GetTypeFromString(TokenString);
			ExpectedTokens = FScanner_PropertyFile::TOKEN_STRING;
			break;
		}

		case FScanner_PropertyFile::TOKEN_STRING:
		{
			FProperty* pProperty = new FProperty;
			pProperty->SetValue(Type, TokenString);
			rValue = FPropertyMapValue<T>(pProperty);
			return true;
		}

		case FScanner_PropertyFile::TOKEN_MAP_BEGIN:
			return ParseMapValue(rScanner, PropertyMapStack, rValue, pContext);

		case FScanner_PropertyFile::TOKEN_ARRAY_BEGIN:
		{
			FArray<FPropertyMapValue<T>> Values;

			while (true)
			{
				FPropertyMapValue<T> Value;
				if (!ParseValue(rScanner, PropertyMapStack, Value, pContext, true))
				{
					Value.Delete();
					for (auto& rTemp : Values)
						rTemp.Delete();
					return false;
				}

				if (Value.IsEmpty())
					break;

				Values.PushBack(Value);

				const auto NextToken = rScanner.ScanNext(TokenString);
				if (NextToken == FScanner_PropertyFile::TOKEN_COMMA)
					continue;
				if (NextToken == FScanner_PropertyFile::TOKEN_ARRAY_END)
					break;

				rScanner.LogError("expected ',' or ']'");

				for (FPropertyMapValue<T>& rTemp : Values)
					rTemp.Delete();

				return false;
			}

			FPropertyMapValue<T>* pArray = new FPropertyMapValue<T> [Values.GetNum()];
			FMemory::Copy(pArray, Values.GetPtr(), Values.GetByteSize());

			rValue = FPropertyMapValue<T>(pArray, Values.GetNum());
			return true;
		}

		case FScanner_PropertyFile::TOKEN_ARRAY_END:
			return true;

		default:
			F_ASSERT(false);
			break;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ParseMapValue
// Description:	Parses a nested map value, assuming the opening '{' has already been consumed
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseMapValue(FScanner_PropertyFile& rScanner, const FArray<FPropertyMap<T>*>& PropertyMapStack, FPropertyMapValue<T>& rValue, LLoadContext* pContext)
{
	auto* pPropertyMap = new FPropertyMap<T>;
	auto NewPropertyMapStack = PropertyMapStack;
	NewPropertyMapStack.PushBack(pPropertyMap);

	if (!ParseMap(rScanner, NewPropertyMapStack, pContext, false))
	{
		delete pPropertyMap;
		return false;
	}

	rValue = FPropertyMapValue<T>(pPropertyMap);
	return true;
}

// ----------------------------------------------------------------
// Function:	Join
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::Join(const FArray<FPropertyMap<T>*>& Stack, const FString& Name, bool bFile, LLoadContext* pContext)
{
	if (bFile)
	{
		const FString JoinFilename = pContext->m_Path + Name;
		FPropertyMap<T> ParentProperties;
		if (ParseTextInternal(JoinFilename, ParentProperties, pContext))
		{
			Stack.GetLast()->Join(ParentProperties);
			return true;
		}
	}
	else
	{
		for (int i = Stack.GetNum() - 2; i >= 0; i--)
		{
			if (Stack[i]->IsMap(Name))
			{
				const FPropertyMap<T>& Super = Stack[i]->GetMap(Name);
				Stack.GetLast()->Join(Super);
				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ParseRect
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
FRect<T2> FPropertyUtil::ParseRect(const FPropertyMap<T>& Properties, const T& Key, const FRect<T2>& Default)
{
	if (Properties.IsProperty(Key))
	{
		const FProperty& Property = Properties.GetProperty(Key);

		if (Property.GetType() == FProperty::T_VEC4)
		{
			vec4 Value;
			Property.GetValue(Value);
			return FRect<T2>::PositionConstruct((T2)Value[0], (T2)Value[1], (T2)Value[2], (T2)Value[3]);
		}
		else
			F_ASSERT_MSG(false, "Rect properties have to use vec4 type");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	ParseMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
FMargin<T2> FPropertyUtil::ParseMargin(const FPropertyMap<T>& Properties, const T& Key, const FMargin<T2>& Default)
{
	if (Properties.IsProperty(Key))
	{
		const FProperty& Property = Properties.GetProperty(Key);

		if (Property.GetType() == FProperty::T_INT32)
		{
			// Uniform margin
			int32 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value);
		}
		else if (Property.GetType() == FProperty::T_FLOAT32)
		{
			// Uniform margin
			float32 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value);
		}
		else if (Property.GetType() == FProperty::T_VEC2)
		{
			// Horizontal and vertical margin
			vec2 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value[0], (T2)Value[1]);
		}
		else if (Property.GetType() == FProperty::T_VEC4)
		{
			// Margin with individual spacing
			vec4 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value[0], (T2)Value[1], (T2)Value[2], (T2)Value[3]);
		}
		else if (Property.GetType() == FProperty::T_STRING)
		{
			return FMargin<T2>(Property.m_Value_pString);
		}
		else
			F_ASSERT_MSG(false, "Margin properties have to use int/float/vec2/vec4 types");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	GetAndSetValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
T2 FPropertyUtil::GetAndSetValue(FPropertyMap<T>& rProperties, const T& Key, const T2& DefaultValue)
{
	T2 Value;

	if (rProperties.GetPropertyValue(Key, Value))
		return Value;

	rProperties.SetPropertyValue(Key, DefaultValue);
	return DefaultValue;
}
