// ----------------------------------------------------------------
// File: propertycontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <framework/base/system.h>
#include <framework/base/libc.h>
#include "propertycontainer.h"

// Names of all types in EValueType. Must match!
static const char *pTypeNames[NFramework::CVariant::T_MAX_TYPES] = {
	"unassigned",
	"bool",
	"int",
	"float",
	"vec2",
	"vec3",
	"vec4",
	"mat4",
	"string"
};

// ----------------------------------------------------------------
// Name:		CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::CVariant() : m_ValueType(T_UNASSIGNED), m_pStringValue(0x0)
{
}

// ----------------------------------------------------------------
// Name:		CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::CVariant(const CVariant &Other) : m_ValueType(T_UNASSIGNED), m_pStringValue(0x0)
{
	*this = Other;
}

// ----------------------------------------------------------------
// Name:		~CVariant
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::~CVariant()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::Clear()
{
	switch (m_ValueType)
	{
		case T_UNASSIGNED:
		case T_BOOL:
		case T_INT32:
		case T_FLOAT32:
		case T_VEC2:
		case T_VEC3:
		case T_VEC4:
		case T_MAT4:
			break;
		case T_STRING:
			SafeArrayDelete(m_pStringValue);
			break;
		default:
			DebugBreak();
	}

	m_ValueType = T_UNASSIGNED;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(bool Value)
{
	Clear();

	m_BoolValue = Value;
	m_ValueType = T_BOOL;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(int32 Value)
{
	Clear();

	m_IntValue = Value;
	m_ValueType = T_INT32;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(fp32 Value)
{
	Clear();

	m_FloatValue = Value;
	m_ValueType = T_FLOAT32;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const vec2 &Value)
{
	Clear();

	m_Vec2Value[0] = Value.x;
	m_Vec2Value[1] = Value.y;
	m_ValueType = T_VEC2;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const vec3 &Value)
{
	Clear();

	m_Vec3Value[0] = Value.x;
	m_Vec3Value[1] = Value.y;
	m_Vec3Value[2] = Value.z;
	m_ValueType = T_VEC3;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const vec4 &Value)
{
	Clear();

	m_Vec4Value[0] = Value.x;
	m_Vec4Value[1] = Value.y;
	m_Vec4Value[2] = Value.z;
	m_Vec4Value[3] = Value.w;
	m_ValueType = T_VEC4;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const ivec2 &Value)
{
	Clear();

	m_Vec2Value[0] = (fp32)Value.x;
	m_Vec2Value[1] = (fp32)Value.y;
	m_ValueType = T_VEC2;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const ivec3 &Value)
{
	Clear();

	m_Vec3Value[0] = (fp32)Value.x;
	m_Vec3Value[1] = (fp32)Value.y;
	m_Vec3Value[2] = (fp32)Value.z;
	m_ValueType = T_VEC3;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const ivec4 &Value)
{
	Clear();

	m_Vec4Value[0] = (fp32)Value.x;
	m_Vec4Value[1] = (fp32)Value.y;
	m_Vec4Value[2] = (fp32)Value.z;
	m_Vec4Value[3] = (fp32)Value.w;
	m_ValueType = T_VEC4;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const char *pValue)
{
	Assert(pValue != 0x0);

	Clear();

	int Length = StringLength(pValue)+1;

	m_pStringValue = new char [Length];
	StringCopy(m_pStringValue, pValue, Length);

	m_ValueType = T_STRING;
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::SetValue(const CString &Value)
{
	SetValue(Value.GetPointer());
}

// ----------------------------------------------------------------
// Name:		SetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::SetValue(EValueType Type, const CString &String)
{
	Clear();

	bool Success = true;
	const char *pStr = String.GetPointer();

	switch (Type)
	{
		case T_UNASSIGNED:
			break;
		case T_BOOL:
			SetValue(bool(StringGetInt(pStr)));
			break;
		case T_INT32:
			SetValue(StringGetInt(pStr));
			break;
		case T_FLOAT32:
			SetValue(StringGetFloat(pStr));
			break;
		case T_VEC2:
		{
			float k[] = { 0.0f,0.0f };
			Success = sscanf(pStr, "%f,%f", &k[0], &k[1]) == 2;
			SetValue(vec2(k[0], k[1]));
			break;
		}
		case T_VEC3:
		{
			float k[] = { 0.0f,0.0f,0.0f };
			Success = sscanf(pStr, "%f,%f,%f", &k[0], &k[1], &k[2]) == 3;
			SetValue(vec3(k[0], k[1], k[2]));
			break;
		}
		case T_VEC4:
		{
			float k[] = { 0.0f,0.0f,0.0f,0.0f };
			Success = sscanf(pStr, "%f,%f,%f,%f", &k[0], &k[1], &k[2], &k[3]) == 4;
			SetValue(vec4(k[0], k[1], k[2], k[3]));
			break;
		}
		case T_MAT4:
			DebugBreak();
			break;
		case T_STRING:
			SetValue(String);
			break;
		default:
			DebugBreak();
	}

	m_ValueType = Type;

	return Success;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(bool &rValue) const
{
	rValue = m_BoolValue;
	return m_ValueType == T_BOOL;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(int32 &rValue) const
{
	rValue = m_IntValue;
	return m_ValueType == T_INT32;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(fp32 &rValue) const
{
	rValue = m_FloatValue;
	return m_ValueType == T_FLOAT32;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(vec2 &rValue) const
{
	rValue.x = m_Vec2Value[0];
	rValue.y = m_Vec2Value[1];
	return m_ValueType == T_VEC2;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(vec3 &rValue) const
{
	rValue.x = m_Vec3Value[0];
	rValue.y = m_Vec3Value[1];
	rValue.z = m_Vec3Value[2];
	return m_ValueType == T_VEC3;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(vec4 &rValue) const
{
	rValue.x = m_Vec4Value[0];
	rValue.y = m_Vec4Value[1];
	rValue.z = m_Vec4Value[2];
	rValue.w = m_Vec4Value[3];
	return m_ValueType == T_VEC4;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(ivec2 &rValue) const
{
	rValue.x = (int)m_Vec2Value[0];
	rValue.y = (int)m_Vec2Value[1];
	return m_ValueType == T_VEC2;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(ivec3 &rValue) const
{
	rValue.x = (int)m_Vec3Value[0];
	rValue.y = (int)m_Vec3Value[1];
	rValue.z = (int)m_Vec3Value[2];
	return m_ValueType == T_VEC3;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(ivec4 &rValue) const
{
	rValue.x = (int)m_Vec4Value[0];
	rValue.y = (int)m_Vec4Value[1];
	rValue.z = (int)m_Vec4Value[2];
	rValue.w = (int)m_Vec4Value[3];
	return m_ValueType == T_VEC4;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(const char *&rValue) const
{
	Assert(m_pStringValue != 0x0);
	rValue = m_pStringValue;
	return m_ValueType == T_STRING;
}

// ----------------------------------------------------------------
// Name:		GetValue
// Description: None
// ----------------------------------------------------------------
bool NFramework::CVariant::GetValue(CString &Value) const
{
	const char *pString;
	if (GetValue(pString))
	{
		Value = pString;
		return true;
	}
	return false;
}

// ----------------------------------------------------------------
// Name:		GetValueAsString
// Description: None
// ----------------------------------------------------------------
NFramework::CString NFramework::CVariant::GetValueAsString() const
{
	const int BufferSize = 512;
	char buf[512];

	switch (m_ValueType)
	{
		case T_UNASSIGNED:
			return "?";
		case T_BOOL:
			StringFormat(buf, BufferSize, "%i", m_BoolValue);
			return buf;
		case T_INT32:
			StringFormat(buf, BufferSize, "%i", m_IntValue);
			return buf;
		case T_FLOAT32:
			StringFormat(buf, BufferSize, "%f", m_FloatValue);
			return buf;
		case T_VEC2:
			StringFormat(buf, BufferSize, "%f, %f", m_Vec2Value[0], m_Vec2Value[1]);
			return buf;
		case T_VEC3:
			StringFormat(buf, BufferSize, "%f, %f, %f", m_Vec3Value[0], m_Vec3Value[1], m_Vec3Value[2]);
			return buf;
		case T_VEC4:
			StringFormat(buf, BufferSize, "%f, %f, %f, %f", m_Vec4Value[0], m_Vec4Value[1], m_Vec4Value[2], m_Vec4Value[3]);
			return buf;
		case T_MAT4:
			DebugBreak();
			return buf;
		case T_STRING:
			Assert(m_pStringValue != 0x0);
			return m_pStringValue;
		default:
			DebugBreak();
	}

	return CString();
}

// ----------------------------------------------------------------
// Name:		GetTypeAsString
// Description: None
// ----------------------------------------------------------------
const char* NFramework::CVariant::GetTypeAsString() const
{
	return pTypeNames[m_ValueType];
}

// ----------------------------------------------------------------
// Name:		GetTypeFromString
// Description: None
// ----------------------------------------------------------------
NFramework::CVariant::EValueType NFramework::CVariant::GetTypeFromString(const CString &TypeName)
{
	for (int i = 0; i < T_MAX_TYPES; i++)
		if (TypeName == pTypeNames[i])
			return (EValueType)i;

	return T_UNASSIGNED;
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void NFramework::CVariant::operator = (const CVariant &Other)
{
	switch (Other.m_ValueType)
	{
		case T_UNASSIGNED:
			break;
		case T_BOOL:
			SetValue(Other.m_BoolValue);
			break;
		case T_INT32:
			SetValue(Other.m_IntValue);
			break;
		case T_FLOAT32:
			SetValue(Other.m_FloatValue);
			break;
		case T_VEC2:
			SetValue(vec2(Other.m_Vec2Value[0], Other.m_Vec2Value[1]));
			break;
		case T_VEC3:
			SetValue(vec3(Other.m_Vec3Value[0], Other.m_Vec3Value[1], Other.m_Vec3Value[2]));
			break;
		case T_VEC4:
			SetValue(vec4(Other.m_Vec4Value[0], Other.m_Vec4Value[1], Other.m_Vec4Value[2], Other.m_Vec4Value[3]));
			break;
		case T_MAT4:
			DebugBreak();
			break;
		case T_STRING:
			SetValue(Other.m_pStringValue);
			break;
		default:
			DebugBreak();
	}
}
