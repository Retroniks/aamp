// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertycontainer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/base/system.h>
#include <framework/math/mat4.h>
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CVariant::CVariant() : m_Type(T_UNASSIGNED), m_Value_pString(0x0)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CVariant::CVariant(const CVariant &Other) : m_Type(T_UNASSIGNED), m_Value_pString(0x0)
{
	*this = Other;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CVariant::~CVariant()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::Clear()
{
	switch (m_Type)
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
			F_SAFEARRAYDELETE(m_Value_pString);
			break;
		default:
			F_BREAKPOINT();
	}

	m_Type = T_UNASSIGNED;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(bool bValue)
{
	Clear();

	m_Value_Bool = bValue;
	m_Type = T_BOOL;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(int32 Value)
{
	Clear();

	m_Value_Int = Value;
	m_Type = T_INT32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(fp32 Value)
{
	Clear();

	m_Value_Float = Value;
	m_Type = T_FLOAT32;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const vec2 &Value)
{
	Clear();

	m_Value_Vec2[0] = Value.x;
	m_Value_Vec2[1] = Value.y;
	m_Type = T_VEC2;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const vec3 &Value)
{
	Clear();

	m_Value_Vec3[0] = Value.x;
	m_Value_Vec3[1] = Value.y;
	m_Value_Vec3[2] = Value.z;
	m_Type = T_VEC3;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const vec4 &Value)
{
	Clear();

	m_Value_Vec4[0] = Value.x;
	m_Value_Vec4[1] = Value.y;
	m_Value_Vec4[2] = Value.z;
	m_Value_Vec4[3] = Value.w;
	m_Type = T_VEC4;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const ivec2 &Value)
{
	Clear();

	m_Value_Vec2[0] = (fp32)Value.x;
	m_Value_Vec2[1] = (fp32)Value.y;
	m_Type = T_VEC2;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const ivec3 &Value)
{
	Clear();

	m_Value_Vec3[0] = (fp32)Value.x;
	m_Value_Vec3[1] = (fp32)Value.y;
	m_Value_Vec3[2] = (fp32)Value.z;
	m_Type = T_VEC3;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const ivec4 &Value)
{
	Clear();

	m_Value_Vec4[0] = (fp32)Value.x;
	m_Value_Vec4[1] = (fp32)Value.y;
	m_Value_Vec4[2] = (fp32)Value.z;
	m_Value_Vec4[3] = (fp32)Value.w;
	m_Type = T_VEC4;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const mat4 &Value)
{
	Clear();

	MemCopy(m_Value_Mat4, Value.GetPtr(), sizeof(m_Value_Mat4));
	m_Type = T_MAT4;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const char *pValue)
{
	F_ASSERT(pValue != 0x0);

	Clear();

	int Length = StringLength(pValue)+1;

	m_Value_pString = new char [Length];
	StringCopy(m_Value_pString, pValue, Length);

	m_Type = T_STRING;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::SetValue(const CString &Value)
{
	SetValue(Value.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::SetValue(EType Type, const CString &String)
{
	Clear();

	bool bSuccess = true;
	const char *pStr = String.GetPtr();

	switch (Type)
	{
		case T_UNASSIGNED:
			break;
		case T_BOOL:
			SetValue(String.GetBool());
			break;
		case T_INT32:
			SetValue(String.GetInt());
			break;
		case T_FLOAT32:
			SetValue(String.GetFloat());
			break;
		case T_VEC2:
		{
			float k[2] = { 0.0f };
			bSuccess = StringParse(pStr, "%f,%f", &k[0], &k[1]) == 2;
			SetValue(vec2(k[0], k[1]));
			break;
		}
		case T_VEC3:
		{
			float k[3] = { 0.0f };
			bSuccess = StringParse(pStr, "%f,%f,%f", &k[0], &k[1], &k[2]) == 3;
			SetValue(vec3(k[0], k[1], k[2]));
			break;
		}
		case T_VEC4:
		{
			float k[4] = { 0.0f };
			bSuccess = StringParse(pStr, "%f,%f,%f,%f", &k[0], &k[1], &k[2], &k[3]) == 4;
			SetValue(vec4(k[0], k[1], k[2], k[3]));
			break;
		}
		case T_MAT4:
		{
			float k[16] = { 0.0f };
			bSuccess = StringParse(pStr,
				"%f,%f,%f,%f, %f,%f,%f,%f, %f,%f,%f,%f, %f,%f,%f,%f",
				&k[0], &k[1], &k[2], &k[3], &k[4], &k[5], &k[6], &k[7],
				&k[8], &k[9], &k[10], &k[11], &k[12], &k[13], &k[14], &k[15]) == 16;
			SetValue(mat4(k));
			break;
		}
		case T_STRING:
			SetValue(String);
			break;
		default:
			F_BREAKPOINT();
	}

	m_Type = Type;

	return bSuccess;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(bool &rValue) const
{
	if (m_Type == T_BOOL)
	{
		rValue = m_Value_Bool;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(int8 &rValue) const
{
	if (m_Type == T_INT32)
	{
		F_ASSERT(m_Value_Int >= -0x80 && m_Value_Int < 0x80);
		rValue = m_Value_Int;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(int16 &rValue) const
{
	if (m_Type == T_INT32)
	{
		F_ASSERT(m_Value_Int >= -0x8000 && m_Value_Int < 0x8000);
		rValue = m_Value_Int;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(int32 &rValue) const
{
	if (m_Type == T_INT32)
	{
		rValue = m_Value_Int;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(fp32 &rValue) const
{
	if (m_Type == T_FLOAT32)
	{
		rValue = m_Value_Float;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(vec2 &rValue) const
{
	if (m_Type == T_VEC2)
	{
		rValue.x = m_Value_Vec2[0];
		rValue.y = m_Value_Vec2[1];
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(vec3 &rValue) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(vec4 &rValue) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(ivec2 &rValue) const
{
	if (m_Type == T_VEC2)
	{
		rValue.x = (int)m_Value_Vec2[0];
		rValue.y = (int)m_Value_Vec2[1];
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(ivec3 &rValue) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(ivec4 &rValue) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(mat4 &rValue) const
{
	if (m_Type == T_MAT4)
	{
		rValue = mat4(m_Value_Mat4);
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(const char *&rValue) const
{
	if (m_Type == T_STRING)
	{
		F_ASSERT(m_Value_pString != 0x0);
		rValue = m_Value_pString;
		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValue(CString &rValue) const
{
	const char *pString;
	if (GetValue(pString))
	{
		rValue = pString;
		return true;
	}
	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::GetValueAsString(CString &rValue) const
{
	const int BufferSize = 512;
	char pBuf[BufferSize];

	switch (m_Type)
	{
		case T_UNASSIGNED:
			return false;
		case T_BOOL:
			StringFormat(pBuf, BufferSize, "%i", m_Value_Bool);
			rValue = pBuf;
			break;
		case T_INT32:
			StringFormat(pBuf, BufferSize, "%i", m_Value_Int);
			rValue = pBuf;
			break;
		case T_FLOAT32:
			StringFormat(pBuf, BufferSize, "%f", m_Value_Float);
			rValue = pBuf;
			break;
		case T_VEC2:
			StringFormat(pBuf, BufferSize, "%f, %f", m_Value_Vec2[0], m_Value_Vec2[1]);
			rValue = pBuf;
			break;
		case T_VEC3:
			StringFormat(pBuf, BufferSize, "%f, %f, %f", m_Value_Vec3[0], m_Value_Vec3[1], m_Value_Vec3[2]);
			rValue = pBuf;
			break;
		case T_VEC4:
			StringFormat(pBuf, BufferSize, "%f, %f, %f, %f", m_Value_Vec4[0], m_Value_Vec4[1], m_Value_Vec4[2], m_Value_Vec4[3]);
			rValue = pBuf;
			break;
		case T_MAT4:
			StringFormat(pBuf, BufferSize,
				"%f,%f,%f,%f, %f,%f,%f,%f, %f,%f,%f,%f, %f,%f,%f,%f",
				m_Value_Mat4[0], m_Value_Mat4[1], m_Value_Mat4[2], m_Value_Mat4[3],
				m_Value_Mat4[4], m_Value_Mat4[5], m_Value_Mat4[6], m_Value_Mat4[7],
				m_Value_Mat4[8], m_Value_Mat4[9], m_Value_Mat4[10], m_Value_Mat4[11],
				m_Value_Mat4[12], m_Value_Mat4[13], m_Value_Mat4[14], m_Value_Mat4[15]);
			rValue = pBuf;
			break;
		case T_STRING:
			F_ASSERT(m_Value_pString != 0x0);
			rValue = m_Value_pString;
			break;
		default:
			F_BREAKPOINT();
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTypeAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const char* NFramework::CVariant::GetTypeAsString() const
{
	return pTypeNames[m_Type];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTypeFromString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CVariant::EType NFramework::CVariant::GetTypeFromString(const CString &TypeName)
{
	for (int i = 0; i < T_MAX_TYPES; i++)
		if (TypeName == pTypeNames[i])
			return (EType)i;

	return T_UNASSIGNED;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CVariant::operator = (const CVariant &Other)
{
	switch (Other.m_Type)
	{
		case T_UNASSIGNED:
			break;
		case T_BOOL:
			SetValue(Other.m_Value_Bool);
			break;
		case T_INT32:
			SetValue(Other.m_Value_Int);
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
			F_BREAKPOINT();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator ==
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::operator == (const CVariant &Other) const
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
			return	m_Value_Int == Other.m_Value_Int;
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
			return StringCompare(m_Value_pString, Other.m_Value_pString) == 0;
			break;
		default:
			F_BREAKPOINT();
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator !=
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CVariant::operator != (const CVariant &Other) const
{
	return !(*this == Other);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConvertStringPCToHashPC
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::ConvertStringPCToHashPC(const CStringPropertyContainer &In, CPropertyContainer &rOut)
{
	rOut.Clear();

	CStringPropertyContainer::CConstVariantIterator VariantIt = In.GetVariantIterator();
	while (VariantIt.IsValid())
	{
		rOut.SetVariant(VariantIt.GetKey(), new CVariant(**VariantIt));
		++VariantIt;
	}

	CStringPropertyContainer::CConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt.IsValid())
	{
		CPropertyContainer *pPC = new CPropertyContainer;
		rOut.SetContainer(ContainerIt.GetKey(), pPC);

		ConvertStringPCToHashPC(**ContainerIt, *pPC);

		++ContainerIt;
	}
}
