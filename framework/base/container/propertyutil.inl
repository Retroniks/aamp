// ----------------------------------------------------------------
// File: propertyutil.inl
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

// ----------------------------------------------------------------
// Function:	ReadText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ReadText(const FString& Filename, FPropertyMap<T>& rProperties, LLoadContext* pContext)
{
	return ParseText(Filename, rProperties, pContext);

	FBlockFileReader File(Filename);
	if (!File.IsReady())
		return false;

	// Format detection
	{
		const fint Position = File.GetPosition();

		LScanner Scanner;
		File.Seek(F_SEEK_BEGIN, Position);
		Scanner.ParseNext(File);

		if (Scanner.IdentifyToken(false) == T_VALUE)
		{
			File.Close();
			return ParseText(Filename, rProperties, pContext);
			return true;
		}

		File.Seek(F_SEEK_BEGIN, Position);
	}

	LLoadContext Context;
	if (!pContext)
		pContext = &Context;
	pContext->m_Path = FPath::FilenameConstruct(Filename).GetDirectories();

	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;
	LScanner Scanner;
	FString ValueData;
	FString LastIdentifier;
	FProperty::LType LastType = FProperty::T_UNASSIGNED;
	FArray<FProperty> PendingPropertyArray;
	FArray<FPropertyMap<T>*> Stack;

	int ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN;
	bool bPropertyArrayDeclaration = false;

	rProperties.Clear();
	Stack.PushBack(&rProperties);

	while (Scanner.ParseNext(File))
	{
		Token = Scanner.IdentifyToken(false);

		if (!(ExpectedTokens & Token))
		{
			const FString Error = FStringFormat("unexpected token '%s': expected 0x%X, got 0x%X", Scanner.GetOutput().GetPtr(), ExpectedTokens, Token);
			ReportError(File, Error, Scanner.GetLineNumber());
			return false;
		}

		switch (Token)
		{
		case T_STRUCT:
		{
			ExpectedTokens = T_IDENTIFIER | T_CURLYBRACKET_BEGIN;
			LastIdentifier = Scanner.GetOutput();
			break;
		}

		case T_IDENTIFIER:
		{
			if (LastToken == T_JOIN)
			{
				const FString& IdentifierString = Scanner.GetOutput();

				if (!Join(Stack, IdentifierString, false, pContext))
				{
					const FString Error = FStringFormat("inherit: '%s' file not found", IdentifierString.GetPtr());
					ReportError(File, Error, Scanner.GetLineNumber());
				}

				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;
			}
			else if (LastToken == T_DATATYPE)
				ExpectedTokens = T_VALUE | T_ARRAY_BEGIN;
			else if (LastToken == T_STRUCT)
				ExpectedTokens = T_CURLYBRACKET_BEGIN;
			else
				F_ASSERT(false);

			LastIdentifier = Scanner.GetOutput();
			break;
		}

		case T_DATATYPE:
		{
			ExpectedTokens = T_IDENTIFIER;
			LastType = FProperty::GetTypeFromString(Scanner.GetOutput());
			if (LastType == FProperty::T_UNASSIGNED)
			{
				const FString Error = FStringFormat("unknown type '%s' used", Scanner.GetOutput().GetPtr());
				ReportError(File, Error, Scanner.GetLineNumber());
				return false;
			}
			break;
		}

		case T_VALUE:
		{
			ValueData = Scanner.GetOutput();
			ValueData.RemoveAll('"');

			if (bPropertyArrayDeclaration)
				ExpectedTokens = T_VALUE | T_ARRAY_END;
			else
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

			if (bPropertyArrayDeclaration)
			{
				// We are currently building a property array so just append this property
				FProperty Property;
				Property.SetValue(LastType, ValueData);
				PendingPropertyArray.PushBack(Property);
			}
			if (LastToken == T_IDENTIFIER)
			{
				// Last token was an identifier which was the key declaration for this single property
				FProperty& rProperty = Stack.GetLast()->GetProperty(LastIdentifier);

				if (!rProperty.SetValue(LastType, ValueData))
				{
					const FString Error = FStringFormat("property value '%s' is erroneous", ValueData.GetPtr());
					ReportError(File, Error, Scanner.GetLineNumber());
				}
			}
			else if (LastToken == T_JOIN)
			{
				if (!Join(Stack, ValueData, true, pContext))
				{
					const FString Error = FStringFormat("inherit: file '%s' not found", ValueData.GetPtr());
					ReportError(File, Error, Scanner.GetLineNumber());
				}
			}
			break;
		}

		case T_CURLYBRACKET_BEGIN:
		{
			ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

			T Key(LastIdentifier);

			if (LastToken == T_STRUCT)
			{
				// If a key wasn't specified generate a key that is guaranteed to be sorted
				Key = T::GenerateSequential(ms_SequentialKey++);
			}

			FPropertyMap<T>* pSubMap = new FPropertyMap<T>;
			Stack.GetLast()->SetMap(Key, pSubMap);
			Stack.PushBack(pSubMap);

			break;
		}

		case T_CURLYBRACKET_END:
		{
			ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

			if (Stack.GetNum() <= 1)
			{
				ReportError(File, "too many '}'?", Scanner.GetLineNumber());
				return false;
			}

			Stack.PopBack();
			break;
		}

		case T_ARRAY_BEGIN:
		{
			// Start property array declaration
			F_ASSERT(!bPropertyArrayDeclaration);
			bPropertyArrayDeclaration = true;
			ExpectedTokens = T_VALUE | T_ARRAY_END;
			break;
		}

		case T_ARRAY_END:
		{
			// Finish property array declaration
			F_ASSERT(bPropertyArrayDeclaration);
			bPropertyArrayDeclaration = false;
			ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

			// Make a copy of all properties in the array
			const int nProperties = PendingPropertyArray.GetNum();
			FPropertyMapValue<T>* pArray = new FPropertyMapValue<T> [nProperties];
			for (int i = 0; i < nProperties; i++)
				pArray[i] = FPropertyMapValue<T>(new FProperty(PendingPropertyArray[i]));

			// Set array
			Stack.GetLast()->SetArray(LastIdentifier, pArray, nProperties);

			// Clear for next declaration
			PendingPropertyArray.Clear();

			break;
		}

		case T_JOIN:
		{
			ExpectedTokens = T_VALUE | T_IDENTIFIER;
			break;
		}

		default:
			F_BREAKPOINT;
		}

		LastToken = Token;
	}

	if (Stack.GetNum() > 1)
	{
		ReportError(File, "unexpected end of file. missing '}'?", Scanner.GetLineNumber());
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseText(const FString& Filename, FPropertyMap<T>& rPropertyMap, LLoadContext* pContext)
{
	FBlockFileReader File(Filename);
	if (!File.IsReady())
		return false;

	LLoadContext Context;
	if (!pContext)
		pContext = &Context;
	pContext->m_Path = FPath::FilenameConstruct(Filename).GetDirectories();

	FScanner_PropertyFile Scanner(File);
	FArray<FPropertyMap<T>*> PropertyMapStack;
	PropertyMapStack.PushBack(&rPropertyMap);

	return ParseMap(Scanner, PropertyMapStack, pContext, true);
}

// ----------------------------------------------------------------
// Function:	ParseMap
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseMap(FScanner_PropertyFile& rScanner, const FArray<FPropertyMap<T>*> PropertyMapStack, LLoadContext* pContext, bool bAllowEOF)
{
	T Key;
	FString TokenString;

	FPropertyMap<T>& rPropertyMap = *PropertyMapStack.GetLast();
	rPropertyMap.Clear();

	int ExpectedTokens = FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_SEQUENTIAL | FScanner_PropertyFile::TOKEN_JOIN;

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
			if (!ParseValue(rScanner, PropertyMapStack, Value, pContext))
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
			ExpectedTokens = FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_SEQUENTIAL | FScanner_PropertyFile::TOKEN_JOIN;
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
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ParseValue(FScanner_PropertyFile& rScanner, const FArray<FPropertyMap<T>*>& PropertyMapStack, FPropertyMapValue<T>& rValue, LLoadContext* pContext)
{
	FString TokenString;
	FProperty::LType Type = FProperty::T_STRING;

	int ExpectedTokens = FScanner_PropertyFile::TOKEN_DATATYPE | FScanner_PropertyFile::TOKEN_STRING | FScanner_PropertyFile::TOKEN_MAP_BEGIN | FScanner_PropertyFile::TOKEN_ARRAY_BEGIN;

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
		case FScanner_PropertyFile::TOKEN_ARRAY_BEGIN:
		{
			FPropertyMapValue<T> Value;
			FArray<FPropertyMapValue<T>> Values;

			while (true)
			{
				// Parse array value
				if (!ParseValue(rScanner, PropertyMapStack, Value, pContext))
				{
					Value.Delete();
					for (auto& rValue : Values)
						rValue.Delete();
					return false;
				}

				// Append value
				Values.PushBack(Value);

				// Get next token and decide if to continue or abort
				const auto NextToken = rScanner.ScanNext(TokenString);
				if (NextToken == FScanner_PropertyFile::TOKEN_COMMA)
					continue;
				if (NextToken == FScanner_PropertyFile::TOKEN_ARRAY_END)
					break;

				rScanner.LogError("expected ',' or ']'");
			}

			FPropertyMapValue<T>* pArray = new FPropertyMapValue<T> [Values.GetNum()];
			FMemory::Copy(pArray, Values.GetPtr(), Values.GetByteSize());

			rValue = FPropertyMapValue<T>(pArray, Values.GetNum());
			return true;
		}
		case FScanner_PropertyFile::TOKEN_ARRAY_END:
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Join
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::Join(const FArray<FPropertyMap<T>*>& Stack, const FString& Name, bool bFile, LLoadContext* pContext)
{
	if (bFile)
	{
		const FString JoinFilename = pContext->m_Path + Name;
		if (FFileSystem::FileExist(JoinFilename))
		{
			FPropertyMap<T> ParentProperties;
			if (ReadText(JoinFilename, ParentProperties, pContext))
			{
				Stack.GetLast()->Join(ParentProperties);
				return true;
			}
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
// Description: N/A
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
			F_ASSERT2(false, "Rect properties have to use vec4 type");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	ParseMargin
// Description: N/A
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
			fp32 Value;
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
			F_ASSERT2(false, "Margin properties have to use int/float/vec2/vec4 types");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	GetAndSetValue
// Description: N/A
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
