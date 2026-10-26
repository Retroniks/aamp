// ----------------------------------------------------------------
// File: property.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include "property.h"

// Enum to string mapping for FProperty::LType
static constexpr const char* PROPERTY_TYPE_NAMES[] = {
	"unassigned",
	"bool",
	"int",
	"int64",
	"float",
	"vec2",
	"vec3",
	"vec4",
	"mat4",
	"string"
};
F_ASSERT_STATIC_MSG(F_ARRAY_LENGTH(PROPERTY_TYPE_NAMES) == FProperty::T_MAX_TYPES, "PROPERTY_TYPE_NAMES must match FProperty::LType");

// ----------------------------------------------------------------
// Function:	FProperty
// Description:	N/A
// ----------------------------------------------------------------
FProperty::FProperty() : m_Value_pString(nullptr), m_Type(T_UNASSIGNED)
{
}

// ----------------------------------------------------------------
// Function:	FProperty
// Description:	N/A
// ----------------------------------------------------------------
FProperty::FProperty(const FProperty& Other) : FProperty()
{
	*this = Other;
}

// ----------------------------------------------------------------
// Function:	FProperty
// Description:	N/A
// ----------------------------------------------------------------
FProperty::FProperty(FProperty&& rOther) noexcept : FProperty()
{
	*this = FMove(rOther);
}

// ----------------------------------------------------------------
// Function:	~FProperty
// Description:	N/A
// ----------------------------------------------------------------
FProperty::~FProperty()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::Clear()
{
	switch (m_Type)
	{
		case T_UNASSIGNED:
		case T_BOOL:
		case T_INT32:
		case T_INT64:
		case T_FLOAT32:
		case T_VEC2:
		case T_VEC3:
		case T_VEC4:
		case T_MAT4:
			break;
		case T_STRING:
			delete [] m_Value_pString;
			m_Value_pString = nullptr;
			break;
		default:
			F_BREAKPOINT;
	}

	m_Type = T_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(bool bValue)
{
	Clear();

	m_Value_Bool = bValue;
	m_Type = T_BOOL;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(int32 Value)
{
	Clear();

	m_Value_Int32 = Value;
	m_Type = T_INT32;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(int64 Value)
{
	Clear();

	m_Value_Int64 = Value;
	m_Type = T_INT64;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(float32 Value)
{
	Clear();

	m_Value_Float = Value;
	m_Type = T_FLOAT32;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(float64 Value)
{
	Clear();

	m_Value_Float = (float32)Value;
	m_Type = T_FLOAT32; // Currently we store float64 as float32
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const vec2& Value)
{
	Clear();

	m_Value_Vec2[0] = Value.x;
	m_Value_Vec2[1] = Value.y;
	m_Type = T_VEC2;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const vec3& Value)
{
	Clear();

	m_Value_Vec3[0] = Value.x;
	m_Value_Vec3[1] = Value.y;
	m_Value_Vec3[2] = Value.z;
	m_Type = T_VEC3;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const vec4& Value)
{
	Clear();

	m_Value_Vec4[0] = Value.x;
	m_Value_Vec4[1] = Value.y;
	m_Value_Vec4[2] = Value.z;
	m_Value_Vec4[3] = Value.w;
	m_Type = T_VEC4;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const ivec2& Value)
{
	Clear();

	m_Value_Vec2[0] = (float32)Value.x;
	m_Value_Vec2[1] = (float32)Value.y;
	m_Type = T_VEC2;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const ivec3& Value)
{
	Clear();

	m_Value_Vec3[0] = (float32)Value.x;
	m_Value_Vec3[1] = (float32)Value.y;
	m_Value_Vec3[2] = (float32)Value.z;
	m_Type = T_VEC3;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const ivec4& Value)
{
	Clear();

	m_Value_Vec4[0] = (float32)Value.x;
	m_Value_Vec4[1] = (float32)Value.y;
	m_Value_Vec4[2] = (float32)Value.z;
	m_Value_Vec4[3] = (float32)Value.w;
	m_Type = T_VEC4;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const mat4& Value)
{
	Clear();

	FMemory::Copy(m_Value_Mat4, Value.GetPtr(), sizeof(m_Value_Mat4));
	m_Type = T_MAT4;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const char* pValue)
{
	F_ASSERT(pValue != nullptr);

	Clear();

	const int Length = FStringTools::Length(pValue)+1;

	m_Value_pString = new char [Length];
	FStringTools::Copy(m_Value_pString, pValue, Length);

	m_Type = T_STRING;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::SetValue(const FString& Value)
{
	SetValue(Value.GetPtr());
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::SetValue(LType Type, const FString& String)
{
	Clear();

	bool bSuccess = true;
	const char* pStr = String.GetPtr();

	switch (Type)
	{
		case T_UNASSIGNED:
			break;
		case T_BOOL:
			SetValue(String.ParseBool());
			break;
		case T_INT32:
			SetValue(String.ParseInt32());
			break;
		case T_INT64:
			SetValue(String.ParseInt64());
			break;
		case T_FLOAT32:
			SetValue(String.ParseFloat32());
			break;
		case T_VEC2:
		{
			float32 k[2] = { 0.0f };
			bSuccess = FStringTools::Parse(pStr, "%g,%g", &k[0], &k[1]) == 2;
			SetValue(vec2(k[0], k[1]));
			break;
		}
		case T_VEC3:
		{
			float32 k[3] = { 0.0f };
			bSuccess = FStringTools::Parse(pStr, "%g,%g,%g", &k[0], &k[1], &k[2]) == 3;
			SetValue(vec3(k[0], k[1], k[2]));
			break;
		}
		case T_VEC4:
		{
			float32 k[4] = { 0.0f };
			bSuccess = FStringTools::Parse(pStr, "%g,%g,%g,%g", &k[0], &k[1], &k[2], &k[3]) == 4;
			SetValue(vec4(k[0], k[1], k[2], k[3]));
			break;
		}
		case T_MAT4:
		{
			float32 k[16] = { 0.0f };
			bSuccess = FStringTools::Parse(pStr,
				"%g,%g,%g,%g, %g,%g,%g,%g, %g,%g,%g,%g, %g,%g,%g,%g",
				&k[0], &k[1], &k[2], &k[3], &k[4], &k[5], &k[6], &k[7],
				&k[8], &k[9], &k[10], &k[11], &k[12], &k[13], &k[14], &k[15]) == 16;
			SetValue(mat4(k));
			break;
		}
		case T_STRING:
			SetValue(String);
			break;
		default:
			F_BREAKPOINT;
	}

	m_Type = Type;

	return bSuccess;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(bool& rValue) const
{
	if (m_Type == T_BOOL)
	{
		rValue = m_Value_Bool;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(int8& rValue) const
{
	if (m_Type == T_INT32)
	{
		rValue = int8(m_Value_Int32);
		F_ASSERT(rValue == m_Value_Int32);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(int16& rValue) const
{
	if (m_Type == T_INT32)
	{
		rValue = int16(m_Value_Int32);
		F_ASSERT(rValue == m_Value_Int32);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(int32& rValue) const
{
	if (m_Type == T_INT32)
	{
		rValue = m_Value_Int32;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(int64& rValue) const
{
	if (m_Type == T_INT64)
	{
		rValue = m_Value_Int64;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(float32& rValue) const
{
	if (m_Type == T_FLOAT32)
	{
		rValue = m_Value_Float;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(float64& rValue) const
{
	if (m_Type == T_FLOAT32)
	{
		rValue = m_Value_Float;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(vec2& rValue) const
{
	if (m_Type == T_VEC2)
	{
		rValue.x = m_Value_Vec2[0];
		rValue.y = m_Value_Vec2[1];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(vec3& rValue) const
{
	if (m_Type == T_VEC3)
	{
		rValue.x = m_Value_Vec3[0];
		rValue.y = m_Value_Vec3[1];
		rValue.z = m_Value_Vec3[2];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(vec4& rValue) const
{
	if (m_Type == T_VEC4)
	{
		rValue.x = m_Value_Vec4[0];
		rValue.y = m_Value_Vec4[1];
		rValue.z = m_Value_Vec4[2];
		rValue.w = m_Value_Vec4[3];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(ivec2& rValue) const
{
	if (m_Type == T_VEC2)
	{
		rValue.x = (int)m_Value_Vec2[0];
		rValue.y = (int)m_Value_Vec2[1];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(ivec3& rValue) const
{
	if (m_Type == T_VEC3)
	{
		rValue.x = (int)m_Value_Vec3[0];
		rValue.y = (int)m_Value_Vec3[1];
		rValue.z = (int)m_Value_Vec3[2];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(ivec4& rValue) const
{
	if (m_Type == T_VEC4)
	{
		rValue.x = (int)m_Value_Vec4[0];
		rValue.y = (int)m_Value_Vec4[1];
		rValue.z = (int)m_Value_Vec4[2];
		rValue.w = (int)m_Value_Vec4[3];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(mat4& rValue) const
{
	if (m_Type == T_MAT4)
	{
		rValue = mat4(m_Value_Mat4);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValue(FString& rValue) const
{
	if (m_Type == T_STRING)
	{
		F_ASSERT(m_Value_pString != nullptr);
		rValue = m_Value_pString;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetValueAsString
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::GetValueAsString(FString& rValue) const
{
	const int BufferSize = 512;
	char pBuf[BufferSize];

	switch (m_Type)
	{
		case T_UNASSIGNED:
			rValue = "?";
			return false;
		case T_BOOL:
			FStringTools::Format(pBuf, BufferSize, "%i", m_Value_Bool);
			rValue = pBuf;
			break;
		case T_INT32:
			FStringTools::Format(pBuf, BufferSize, "%i", m_Value_Int32);
			rValue = pBuf;
			break;
		case T_INT64:
			FStringTools::Format(pBuf, BufferSize, "%ll", m_Value_Int64);
			rValue = pBuf;
			break;
		case T_FLOAT32:
			FStringTools::Format(pBuf, BufferSize, "%g", m_Value_Float);
			rValue = pBuf;
			break;
		case T_VEC2:
			FStringTools::Format(pBuf, BufferSize, "%g, %g", m_Value_Vec2[0], m_Value_Vec2[1]);
			rValue = pBuf;
			break;
		case T_VEC3:
			FStringTools::Format(pBuf, BufferSize, "%g, %g, %g", m_Value_Vec3[0], m_Value_Vec3[1], m_Value_Vec3[2]);
			rValue = pBuf;
			break;
		case T_VEC4:
			FStringTools::Format(pBuf, BufferSize, "%g, %g, %g, %g", m_Value_Vec4[0], m_Value_Vec4[1], m_Value_Vec4[2], m_Value_Vec4[3]);
			rValue = pBuf;
			break;
		case T_MAT4:
			FStringTools::Format(pBuf, BufferSize,
				"%g,%g,%g,%g, %g,%g,%g,%g, %g,%g,%g,%g, %g,%g,%g,%g",
				m_Value_Mat4[0], m_Value_Mat4[1], m_Value_Mat4[2], m_Value_Mat4[3],
				m_Value_Mat4[4], m_Value_Mat4[5], m_Value_Mat4[6], m_Value_Mat4[7],
				m_Value_Mat4[8], m_Value_Mat4[9], m_Value_Mat4[10], m_Value_Mat4[11],
				m_Value_Mat4[12], m_Value_Mat4[13], m_Value_Mat4[14], m_Value_Mat4[15]);
			rValue = pBuf;
			break;
		case T_STRING:
			F_ASSERT(m_Value_pString != nullptr);
			rValue = m_Value_pString;
			break;
		default:
			F_BREAKPOINT;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetTypeAsString
// Description:	N/A
// ----------------------------------------------------------------
const char* FProperty::GetTypeAsString() const
{
	return PROPERTY_TYPE_NAMES[m_Type];
}

// ----------------------------------------------------------------
// Function:	GetTypeFromString
// Description:	N/A
// ----------------------------------------------------------------
FProperty::LType FProperty::GetTypeFromString(const FString& TypeName)
{
	for (int i = 0; i < T_MAX_TYPES; i++)
	{
		if (TypeName == PROPERTY_TYPE_NAMES[i])
			return (LType)i;
	}

	return T_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::operator = (const FProperty& Other)
{
	if (this != &Other)
	{
		switch (Other.m_Type)
		{
			case T_UNASSIGNED:
				Clear();
				break;
			case T_BOOL:
				SetValue(Other.m_Value_Bool);
				break;
			case T_INT32:
				SetValue(Other.m_Value_Int32);
				break;
			case T_INT64:
				SetValue(Other.m_Value_Int64);
				break;
			case T_FLOAT32:
				SetValue(Other.m_Value_Float);
				break;
			case T_VEC2:
				SetValue(vec2(Other.m_Value_Vec2[0], Other.m_Value_Vec2[1]));
				break;
			case T_VEC3:
				SetValue(vec3(Other.m_Value_Vec3[0], Other.m_Value_Vec3[1], Other.m_Value_Vec3[2]));
				break;
			case T_VEC4:
				SetValue(vec4(Other.m_Value_Vec4[0], Other.m_Value_Vec4[1], Other.m_Value_Vec4[2], Other.m_Value_Vec4[3]));
				break;
			case T_MAT4:
				SetValue(mat4(Other.m_Value_Mat4));
				break;
			case T_STRING:
				SetValue(Other.m_Value_pString);
				break;
			default:
				F_BREAKPOINT;
		}
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
void FProperty::operator = (FProperty&& rOther) noexcept
{
	if (this != &rOther)
	{
		FMemory::Copy(this, &rOther, sizeof(FProperty));
		FMemory::Zero(&rOther, sizeof(FProperty));
	}
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::operator == (const FProperty& Other) const
{
	if (m_Type != Other.m_Type)
		return false;

	switch (m_Type)
	{
		case T_UNASSIGNED:
			return true;
		case T_BOOL:
			return	m_Value_Bool == Other.m_Value_Bool;
		case T_INT32:
			return	m_Value_Int32 == Other.m_Value_Int32;
		case T_INT64:
			return	m_Value_Int64 == Other.m_Value_Int64;
		case T_FLOAT32:
			return	m_Value_Float == Other.m_Value_Float;
		case T_VEC2:
			return	m_Value_Vec2[0] == Other.m_Value_Vec2[0] &&
					m_Value_Vec2[1] == Other.m_Value_Vec2[1];
		case T_VEC3:
			return	m_Value_Vec3[0] == Other.m_Value_Vec3[0] &&
					m_Value_Vec3[1] == Other.m_Value_Vec3[1] &&
					m_Value_Vec3[2] == Other.m_Value_Vec3[2];
		case T_VEC4:
			return	m_Value_Vec4[0] == Other.m_Value_Vec4[0] &&
					m_Value_Vec4[1] == Other.m_Value_Vec4[1] &&
					m_Value_Vec4[2] == Other.m_Value_Vec4[2] &&
					m_Value_Vec4[3] == Other.m_Value_Vec4[3];
		case T_MAT4:
			for (int i = 16; i--;)
			{
				if (m_Value_Mat4[i] != Other.m_Value_Mat4[i])
					return false;
			}
			return true;
		case T_STRING:
			return FStringTools::Compare(m_Value_pString, Other.m_Value_pString) == 0;
			break;
		default:
			F_BREAKPOINT;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	N/A
// ----------------------------------------------------------------
bool FProperty::operator != (const FProperty& Other) const
{
	return !(*this == Other);
}
