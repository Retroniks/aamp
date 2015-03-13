// ----------------------------------------------------------------
// File: property.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/mat4.h>

// ----------------------------------------------------------------
// Class:		FProperty
// Description: Variant property container
// ----------------------------------------------------------------
class FProperty
{
public:
	enum LType
	{
		T_UNASSIGNED,
		T_BOOL,
		T_INT32,
		T_FLOAT32,
		T_VEC2,
		T_VEC3,
		T_VEC4,
		T_MAT4,
		T_STRING,
		T_MAX_TYPES
	};

public:
	FProperty();
	FProperty(const FProperty&);
	~FProperty();

	// Deallocates any memory and set type to T_UNASSIGNED
	void Clear();

	// Set value
	void SetValue(bool bValue);
	void SetValue(int32 Value);
	void SetValue(fp32 Value);
	void SetValue(const vec2& Value);
	void SetValue(const vec3& Value);
	void SetValue(const vec4& Value);
	void SetValue(const FMatrix4& Value);
	void SetValue(const ivec2& Value);
	void SetValue(const ivec3& Value);
	void SetValue(const ivec4& Value);
	void SetValue(const char* pValue);
	void SetValue(const FString& Value);
	bool SetValue(LType, const FString&);

	// Get value
	bool GetValue(bool& rValue) const;
	bool GetValue(int8& rValue) const;
	bool GetValue(int16& rValue) const;
	bool GetValue(int32& rValue) const;
	bool GetValue(fp32& rValue) const;
	bool GetValue(vec2& rValue) const;
	bool GetValue(vec3& rValue) const;
	bool GetValue(vec4& rValue) const;
	bool GetValue(FMatrix4& rValue) const;
	bool GetValue(ivec2& rValue) const;
	bool GetValue(ivec3& rValue) const;
	bool GetValue(ivec4& rValue) const;
	bool GetValue(const char *&rValue) const;
	bool GetValue(FString& rValue) const;

	// Return type as a string
	const char* GetTypeAsString() const;
	// Return value as a string ("int", "float" etc)
	bool GetValueAsString(FString& rValue) const;
	// Returns the current type
	LType GetType() const { return LType(m_Type); }
	// Returns true if the current type is the specified type
	bool IsType(LType Type)	const { return m_Type == Type; }
	// Convert a string type to type enum
	static LType GetTypeFromString(const FString&);

	// Operators
	void operator = (const FProperty&);
	bool operator == (const FProperty&) const;
	bool operator != (const FProperty&) const;

public:
	union
	{
		bool	m_Value_Bool;
		int32	m_Value_Int;
		fp32	m_Value_Float;
		fp32	m_Value_Vec2[2];
		fp32	m_Value_Vec3[3];
		fp32	m_Value_Vec4[4];
		fp32	m_Value_Mat4[16];
		char*	m_Value_pString;
	};

	LType m_Type : 8;
};
