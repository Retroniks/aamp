// ----------------------------------------------------------------
// File: property.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/mat4.h>

class FString;

// ----------------------------------------------------------------
// Class:		FProperty
// Description:	Variant value container
// ----------------------------------------------------------------
class FProperty
{
public:
	enum LType
	{
		T_UNASSIGNED,
		T_BOOL,
		T_INT32,
		T_INT64,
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
	FProperty(FProperty&&) noexcept;
	~FProperty();

	// Deallocates any memory and set type to T_UNASSIGNED
	void Clear();

	// Sets the value as a bool
	void SetValue(bool bValue);
	// Sets the value as a 32-bit integer
	void SetValue(int32 Value);
	// Sets the value as a 64-bit integer
	void SetValue(int64 Value);
	// Sets the value as a 32-bit float
	void SetValue(float32 Value);
	// Sets the value as a 64-bit float
	void SetValue(float64 Value);
	// Sets the value as a vector of 2 floats
	void SetValue(const vec2& Value);
	// Sets the value as a vector of 3 floats
	void SetValue(const vec3& Value);
	// Sets the value as a vector of 4 floats
	void SetValue(const vec4& Value);
	// Sets the value as a vector of 2 integers
	void SetValue(const ivec2& Value);
	// Sets the value as a vector of 3 integers
	void SetValue(const ivec3& Value);
	// Sets the value as a vector of 3 integers
	void SetValue(const ivec4& Value);
	// Sets the value as a 4x4 matrix
	void SetValue(const mat4& Value);
	// Sets the value as a string
	void SetValue(const char* pValue);
	// Sets the value as a string
	void SetValue(const FString& Value);
	// Parses the string as a value of the specified type and sets it
	bool SetValue(LType, const FString&);

	// Gets the value as a bool and returns true on success
	bool GetValue(bool& rValue) const;
	// Gets the value as a int8 and returns true on success
	bool GetValue(int8& rValue) const;
	// Gets the value as a int16 and returns true on success
	bool GetValue(int16& rValue) const;
	// Gets the value as a int32 and returns true on success
	bool GetValue(int32& rValue) const;
	// Gets the value as a int64 and returns true on success
	bool GetValue(int64& rValue) const;
	// Gets the value as a float32 and returns true on success
	bool GetValue(float32& rValue) const;
	// Gets the value as a float32 and returns true on success
	bool GetValue(float64& rValue) const;
	// Gets the value as a vec2 and returns true on success
	bool GetValue(vec2& rValue) const;
	// Gets the value as a vec3 and returns true on success
	bool GetValue(vec3& rValue) const;
	// Gets the value as a vec4 and returns true on success
	bool GetValue(vec4& rValue) const;
	// Gets the value as a ivec2 and returns true on success
	bool GetValue(ivec2& rValue) const;
	// Gets the value as a ivec3 and returns true on success
	bool GetValue(ivec3& rValue) const;
	// Gets the value as a ivec4 and returns true on success
	bool GetValue(ivec4& rValue) const;
	// Gets the value as a FMatrix4 and returns true on success
	bool GetValue(mat4& rValue) const;
	// Gets the value as a string and returns true on success
	//bool GetValue(const char*& rValue) const;
	// Gets the value as a string and returns true on success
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
	void operator = (FProperty&&) noexcept;
	bool operator == (const FProperty&) const;
	bool operator != (const FProperty&) const;

public:
	union
	{
		bool	m_Value_Bool;
		int32	m_Value_Int32;
		int64	m_Value_Int64;
		float32	m_Value_Float;
		float32	m_Value_Vec2[2];
		float32	m_Value_Vec3[3];
		float32	m_Value_Vec4[4];
		float32	m_Value_Mat4[16];
		char*	m_Value_pString;
	};

	LType m_Type : 8;
};
