// ----------------------------------------------------------------
// File: color.h
//
// Copyright (c) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>
#include <framework/base/io/serialize.h>
#include <framework/base/math/vec4.h>

#define F_COLOR_I2F(x) ((x) * (1.0f / 255.0f))
#define F_COLOR_F2I(x) uint8((x) * 255.0f)
#define F_COLOR_F2IC(x) uint8(FClamp(int((x) * 255.0f), 0, 255))

// Encoding used by a color value
enum class FColorSpace
{
	SRGB,
	LINEAR
};

template <FColorSpace TSpace> class FColor32Impl;
template <FColorSpace TSpace> class FColor128Impl;

using FColor32 = FColor32Impl<FColorSpace::SRGB>;
using FColor32Linear = FColor32Impl<FColorSpace::LINEAR>;
using FColor128sRGB = FColor128Impl<FColorSpace::SRGB>;
using FColor128Linear = FColor128Impl<FColorSpace::LINEAR>;

// ----------------------------------------------------------------
// Class:		FColor32Impl
// Description:	32-bit RGBA color representation
// ----------------------------------------------------------------
template <FColorSpace TSpace>
class FColor32Impl
{
public:
	// Construct a black color
	constexpr FColor32Impl() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	explicit constexpr FColor32Impl(float32 X) : m_R(F_COLOR_F2I(X)), m_G(F_COLOR_F2I(X)), m_B(F_COLOR_F2I(X)), m_A(F_COLOR_F2I(X)) { }
	// Construct from four RGBA values ranging from 0 to 1
	explicit constexpr FColor32Impl(float32 R, float32 G, float32 B, float32 A = 1.0f) : m_R(F_COLOR_F2I(R)), m_G(F_COLOR_F2I(G)), m_B(F_COLOR_F2I(B)), m_A(F_COLOR_F2I(A)) { }
	// Construct from a single value ranging from 0 to 255
	explicit constexpr FColor32Impl(uint8 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from a single 32-bit value with 8-bits components in order RGBA
	explicit constexpr FColor32Impl(uint32 c) : m_R(c >> 24), m_G((c >> 16) & 0xFF), m_B((c >> 8) & 0xFF), m_A(c & 0xFF) { }
	// Construct from four RGBA values ranging from 0 to 255
	explicit constexpr FColor32Impl(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from four RGBA values ranging from 0 to 255
	explicit constexpr FColor32Impl(int R, int G, int B, int A = 255) : m_R((uint8)R), m_G((uint8)G), m_B((uint8)B), m_A((uint8)A) { }
	// Construct from another color but with a new alpha ranging from 0 to 1
	explicit constexpr FColor32Impl(const FColor32Impl& RGB, float32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_F2I(A)) { }
	// Construct from another color but with a new alpha ranging from 0 to 255
	explicit constexpr FColor32Impl(const FColor32Impl& RGB, uint8 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from a vec3 ranging from 0 to 1
	explicit constexpr FColor32Impl(const vec3& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(255) { }
	// Construct from a vec4 ranging from 0 to 1
	explicit constexpr FColor32Impl(const vec4& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(F_COLOR_F2IC(v.w)) { }
	// Construct from a ivec3 ranging from 0 to 255
	explicit constexpr FColor32Impl(const ivec3& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A(255) { }
	// Construct from a ivec4 ranging from 0 to 255
	explicit constexpr FColor32Impl(const ivec4& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A((uint8)v.w) { }

	// Make this a white color
	constexpr void SetWhite() { m_R = m_G = m_B = m_A = 255; }
	// Make this a black color
	constexpr void SetBlack() { m_R = m_G = m_B = 0; m_A = 255; }

	// Set red component as a byte
	constexpr void SetRedI8(uint8 R) { m_R = R; }
	// Set green component as a byte
	constexpr void SetGreenI8(uint8 G) { m_G = G; }
	// Set blue component as a byte
	constexpr void SetBlueI8(uint8 B) { m_B = B; }
	// Set alpha component as a byte
	constexpr void SetAlphaI8(uint8 A) { m_A = A; }
	// Set red component as a float
	constexpr void SetRedF32(float32 R) { m_R = F_COLOR_F2I(R); }
	// Set green component as a float
	constexpr void SetGreenF32(float32 G) { m_G = F_COLOR_F2I(G); }
	// Set blue component as a float
	constexpr void SetBlueF32(float32 B) { m_B = F_COLOR_F2I(B); }
	// Set alpha component as a float
	constexpr void SetAlphaF32(float32 A) { m_A = F_COLOR_F2I(A); }

	// Returns the red component as a byte
	constexpr uint8 GetRedI8() const { return m_R; }
	// Returns the green component as a byte
	constexpr uint8 GetGreenI8() const { return m_G; }
	// Returns the blue component as a byte
	constexpr uint8 GetBlueI8() const { return m_B; }
	// Returns the alpha component as a byte
	constexpr uint8 GetAlphaI8() const { return m_A; }
	// Returns the red component as a float
	constexpr float32 GetRedF32() const { return F_COLOR_I2F(m_R); }
	// Returns the green component as a float
	constexpr float32 GetGreenF32() const { return F_COLOR_I2F(m_G); }
	// Returns the blue component as a float
	constexpr float32 GetBlueF32() const { return F_COLOR_I2F(m_B); }
	// Returns the alpha component as a float
	constexpr float32 GetAlphaF32() const { return F_COLOR_I2F(m_A); }
	// Returns a 32-bit integer with RGBA byte order
	constexpr uint32 GetRGBA32() const { return (GetRedI8() << 24) | (GetGreenI8() << 16) | (GetBlueI8() << 8) | GetAlphaI8(); }
	// Returns a 32-bit integer with BGRA byte order
	constexpr uint32 GetBGRA32() const { return (GetBlueI8() << 24) | (GetGreenI8() << 16) | (GetRedI8() << 8) | GetAlphaI8(); }
	// Returns a 32-bit integer with ARGB byte order
	constexpr uint32 GetARGB32() const { return (GetAlphaI8() << 24) | (GetRedI8() << 16) | (GetGreenI8() << 8) | GetBlueI8(); }
	// Returns a 32-bit integer with ABGR byte order
	constexpr uint32 GetABGR32() const { return (GetAlphaI8() << 24) | (GetBlueI8() << 16) | (GetGreenI8() << 8) | GetRedI8(); }
	// Returns normalized RGBA values
	constexpr vec4 ToVec4() const { return vec4(GetRedF32(), GetGreenF32(), GetBlueF32(), GetAlphaF32()); }
	// Returns normalized RGB values
	constexpr vec3 ToVec3() const { return vec3(GetRedF32(), GetGreenF32(), GetBlueF32()); }

	// Interpolate to destination color
	void LerpTo(const FColor32Impl& DestinationColor, float32 t) requires (TSpace == FColorSpace::LINEAR)
	{
		m_R = uint8(FMath::RoundToInt32(FMath::Lerp(float32(m_R), float32(DestinationColor.m_R), t)));
		m_G = uint8(FMath::RoundToInt32(FMath::Lerp(float32(m_G), float32(DestinationColor.m_G), t)));
		m_B = uint8(FMath::RoundToInt32(FMath::Lerp(float32(m_B), float32(DestinationColor.m_B), t)));
		m_A = uint8(FMath::RoundToInt32(FMath::Lerp(float32(m_A), float32(DestinationColor.m_A), t)));
	}

	// Arithmetic operators
	constexpr FColor32Impl operator + (const FColor32Impl& c) const requires (TSpace == FColorSpace::LINEAR) { return FColor32Impl(FClamp((int)m_R + c.m_R, 0, 255), FClamp((int)m_G + c.m_G, 0, 255), FClamp((int)m_B + c.m_B, 0, 255), FClamp((int)m_A + c.m_A, 0, 255)); }
	constexpr FColor32Impl operator - (const FColor32Impl& c) const requires (TSpace == FColorSpace::LINEAR) { return FColor32Impl(FClamp((int)m_R - c.m_R, 0, 255), FClamp((int)m_G - c.m_G, 0, 255), FClamp((int)m_B - c.m_B, 0, 255), FClamp((int)m_A - c.m_A, 0, 255)); }
	constexpr FColor32Impl operator * (const FColor32Impl& c) const requires (TSpace == FColorSpace::LINEAR) { return FColor32Impl(FClamp((int)m_R * c.m_R / 255, 0, 255), FClamp((int)m_G * c.m_G / 255, 0, 255), FClamp((int)m_B * c.m_B / 255, 0, 255), FClamp((int)m_A * c.m_A / 255, 0, 255)); }
	constexpr void operator *= (const FColor32Impl& c) requires (TSpace == FColorSpace::LINEAR) { *this = *this * c; }
	constexpr void operator += (const FColor32Impl& c) requires (TSpace == FColorSpace::LINEAR) { *this = *this + c; }
	constexpr void operator -= (const FColor32Impl& c) requires (TSpace == FColorSpace::LINEAR) { *this = *this - c; }

	// Comparison operators
	constexpr bool operator == (const FColor32Impl& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	constexpr bool operator != (const FColor32Impl& c) const { return !(*this == c); }

	// Deserialize
	friend FReader& operator >> (FReader& s, FColor32Impl& c) { return s >> c.m_R >> c.m_G >> c.m_B >> c.m_A; }
	// Serialize
	friend FWriter& operator << (FWriter& s, const FColor32Impl& c) { return s << c.m_R << c.m_G << c.m_B << c.m_A; }

public:
	uint8 m_R;
	uint8 m_G;
	uint8 m_B;
	uint8 m_A;
};

// ----------------------------------------------------------------
// Class:		FColor128Impl
// Description:	Linear-light RGBA floating point color representation
// ----------------------------------------------------------------
template <>
class FColor128Impl<FColorSpace::LINEAR>
{
public:
	// Construct a black color
	constexpr FColor128Impl() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	explicit constexpr FColor128Impl(float32 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from four RGBA values ranging from 0 to 1
	explicit constexpr FColor128Impl(float32 R, float32 G, float32 B, float32 A = 1.0f) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from a single value ranging from 0 to 255
	explicit constexpr FColor128Impl(uint8 c) : m_R(F_COLOR_I2F(c)), m_G(F_COLOR_I2F(c)), m_B(F_COLOR_I2F(c)), m_A(F_COLOR_I2F(c)) { }
	// Construct from a single value ranging from 0 to 255
	explicit constexpr FColor128Impl(uint32 c) : m_R(F_COLOR_I2F(c >> 24)), m_G(F_COLOR_I2F((c >> 16) & 0xFF)), m_B(F_COLOR_I2F((c >> 8) & 0xFF)), m_A(F_COLOR_I2F(c & 0xFF)) { }
	// Construct from four RGBA values ranging from 0 to 255
	explicit constexpr FColor128Impl(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(F_COLOR_I2F(R)), m_G(F_COLOR_I2F(G)), m_B(F_COLOR_I2F(B)), m_A(F_COLOR_I2F(A)) { }
	// Construct from another color but with a new alpha ranging from 0 to 1
	explicit constexpr FColor128Impl(const FColor128Impl& RGB, float32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from another color but with a new alpha ranging from 0 to 255
	explicit constexpr FColor128Impl(const FColor128Impl& RGB, uint32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_I2F(A)) { }
	// Construct from a vec3 ranging from 0 to 1
	explicit constexpr FColor128Impl(const vec3& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(1.0f) { }
	// Construct from a vec4 ranging from 0 to 1
	explicit constexpr FColor128Impl(const vec4& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(v.w) { }
	// Construct from a ivec3 ranging from 0 to 255
	explicit constexpr FColor128Impl(const ivec3& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(1.0f) { }
	// Construct from a ivec4 ranging from 0 to 255
	explicit constexpr FColor128Impl(const ivec4& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(F_COLOR_I2F(v.w)) { }

	// Clamp RGBA from 0 to 1
	void Saturate();
	// Clamp RGBA from 0 to 1
	FColor128Impl GetSaturated() const;

	// Make this a white color
	constexpr void SetWhite() { m_R = m_G = m_B = m_A = 1.0f; }
	// Make this a black color
	constexpr void SetBlack() { m_R = m_G = m_B = m_A = 0.0f; }

	// Set red component as a float
	constexpr void SetRedF32(float32 R) { m_R = R; }
	// Set green component as a float
	constexpr void SetGreenF32(float32 G) { m_G = G; }
	// Set blue component as a float
	constexpr void SetBlueF32(float32 B) { m_B = B; }
	// Set alpha component as a float
	constexpr void SetAlphaF32(float32 A) { m_A = A; }

	// Returns the red component as a byte
	constexpr uint8 GetRedI8() const { return F_COLOR_F2I(m_R); }
	// Returns the green component as a byte
	constexpr uint8 GetGreenI8() const { return F_COLOR_F2I(m_G); }
	// Returns the blue component as a byte
	constexpr uint8 GetBlueI8() const { return F_COLOR_F2I(m_B); }
	// Returns the alpha component as a byte
	constexpr uint8 GetAlphaI8() const { return F_COLOR_F2I(m_A); }
	// Returns the red component as a byte
	constexpr float32 GetRedF32() const { return m_R; }
	// Returns the green component as a byte
	constexpr float32 GetGreenF32() const { return m_G; }
	// Returns the blue component as a byte
	constexpr float32 GetBlueF32() const { return m_B; }
	// Returns the alpha component as a byte
	constexpr float32 GetAlphaF32() const { return m_A; }
	// Returns a 32-bit integer with RGBA byte order
	constexpr uint32 GetRGBA32() const { return (GetRedI8() << 24) | (GetGreenI8() << 16) | (GetBlueI8() << 8) | GetAlphaI8(); }
	// Returns a 32-bit integer with BGRA byte order
	constexpr uint32 GetBGRA32() const { return (GetBlueI8() << 24) | (GetGreenI8() << 16) | (GetRedI8() << 8) | GetAlphaI8(); }
	// Returns a 32-bit integer with ARGB byte order
	constexpr uint32 GetARGB32() const { return (GetAlphaI8() << 24) | (GetRedI8() << 16) | (GetGreenI8() << 8) | GetBlueI8(); }
	// Returns a 32-bit integer with ABGR byte order
	constexpr uint32 GetABGR32() const { return (GetAlphaI8() << 24) | (GetBlueI8() << 16) | (GetGreenI8() << 8) | GetRedI8(); }
	// Returns a vec4 with RGBA values
	constexpr vec4 ToVec4() const { return vec4(m_R, m_G, m_B, m_A); }
	// Returns a vec3 with RGB values
	constexpr vec3 ToVec3() const { return vec3(m_R, m_G, m_B); }

	// Arithmetic operators
	constexpr FColor128Impl operator + (const FColor128Impl& c) const { return FColor128Impl(m_R + c.m_R, m_G + c.m_G, m_B + c.m_B, m_A + c.m_A); }
	constexpr FColor128Impl operator - (const FColor128Impl& c) const { return FColor128Impl(m_R - c.m_R, m_G - c.m_G, m_B - c.m_B, m_A - c.m_A); }
	constexpr FColor128Impl operator * (const FColor128Impl& c) const { return FColor128Impl(m_R * c.m_R, m_G * c.m_G, m_B * c.m_B, m_A * c.m_A); }
	constexpr FColor128Impl operator * (float32 s) const { return FColor128Impl(m_R * s, m_G * s, m_B * s, m_A * s); }
	friend constexpr FColor128Impl operator * (float32 s, const FColor128Impl& c) { return c * s; }
	constexpr FColor128Impl operator / (float32 s) const { return FColor128Impl(m_R / s, m_G / s, m_B / s, m_A / s); }
	constexpr void operator *= (float32 s) { m_R *= s; m_G *= s; m_B *= s; m_A *= s; }
	constexpr void operator /= (float32 s) { m_R /= s; m_G /= s; m_B /= s; m_A /= s; }
	constexpr void operator *= (const FColor128Impl& c) { m_R *= c.m_R; m_G *= c.m_G; m_B *= c.m_B; m_A *= c.m_A; }
	constexpr void operator += (const FColor128Impl& c) { m_R += c.m_R; m_G += c.m_G; m_B += c.m_B; m_A += c.m_A; }
	constexpr void operator -= (const FColor128Impl& c) { m_R -= c.m_R; m_G -= c.m_G; m_B -= c.m_B; m_A -= c.m_A; }

	// Comparison operators
	constexpr bool operator == (const FColor128Impl& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	constexpr bool operator != (const FColor128Impl& c) const { return !(*this == c); }

	// Deserialize
	friend FReader& operator >> (FReader& s, FColor128Impl& c) { return s >> c.m_R >> c.m_G >> c.m_B >> c.m_A; }
	// Serialize
	friend FWriter& operator << (FWriter& s, const FColor128Impl& c) { return s << c.m_R << c.m_G << c.m_B << c.m_A; }

public:
	float32 m_R;
	float32 m_G;
	float32 m_B;
	float32 m_A;
};

// ----------------------------------------------------------------
// Class:		FColor128Impl
// Description:	Floating point sRGB color without linear arithmetic
// ----------------------------------------------------------------
template <>
class FColor128Impl<FColorSpace::SRGB>
{
public:
	// Construct a black color
	constexpr FColor128Impl() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from four encoded sRGB values ranging from 0 to 1
	explicit constexpr FColor128Impl(float32 R, float32 G, float32 B, float32 A = 1.0f) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from an 8-bit sRGB color
	explicit constexpr FColor128Impl(const FColor32& Color) : m_R(Color.GetRedF32()), m_G(Color.GetGreenF32()), m_B(Color.GetBlueF32()), m_A(Color.GetAlphaF32()) { }
	// Construct from an encoded sRGB color with a new alpha value
	explicit constexpr FColor128Impl(const FColor128Impl& RGB, float32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }

	// Returns the encoded red component
	constexpr float32 GetRedF32() const { return m_R; }
	// Returns the encoded green component
	constexpr float32 GetGreenF32() const { return m_G; }
	// Returns the encoded blue component
	constexpr float32 GetBlueF32() const { return m_B; }
	// Returns the alpha component
	constexpr float32 GetAlphaF32() const { return m_A; }
	// Returns encoded RGB values
	constexpr vec3 ToVec3() const { return vec3(m_R, m_G, m_B); }
	// Returns encoded RGBA values
	constexpr vec4 ToVec4() const { return vec4(m_R, m_G, m_B, m_A); }

	// Comparison operators
	constexpr bool operator == (const FColor128Impl& Color) const { return m_R == Color.m_R && m_G == Color.m_G && m_B == Color.m_B && m_A == Color.m_A; }
	constexpr bool operator != (const FColor128Impl& Color) const { return !(*this == Color); }

	// Deserialize
	friend FReader& operator >> (FReader& Stream, FColor128Impl& Color) { return Stream >> Color.m_R >> Color.m_G >> Color.m_B >> Color.m_A; }
	// Serialize
	friend FWriter& operator << (FWriter& Stream, const FColor128Impl& Color) { return Stream << Color.m_R << Color.m_G << Color.m_B << Color.m_A; }

public:
	float32 m_R;
	float32 m_G;
	float32 m_B;
	float32 m_A;
};

// ----------------------------------------------------------------
// Namespace: 	FColorTransfer
// Description:	Exact sRGB transfer functions for encoded color values
// ----------------------------------------------------------------
namespace FColorTransfer
{
	// Decode a normalized sRGB channel to linear space
	F_INLINE float32 SRGBToLinear(float32 Value)
	{
		Value = FClamp01(Value);
		return Value <= 0.04045f ? Value / 12.92f : FMath::Pow((Value + 0.055f) / 1.055f, 2.4f);
	}

	// Encode a normalized linear channel to sRGB space
	F_INLINE float32 LinearToSRGB(float32 Value)
	{
		Value = FClamp01(Value);
		return Value <= 0.0031308f ? Value * 12.92f : 1.055f * FMath::Pow(Value, 1.0f / 2.4f) - 0.055f;
	}

	// Decode floating-point sRGB RGB channels while preserving linear alpha
	F_INLINE FColor128Linear ToLinear(const FColor128sRGB& Color)
	{
		return FColor128Linear(SRGBToLinear(Color.m_R), SRGBToLinear(Color.m_G), SRGBToLinear(Color.m_B), Color.m_A);
	}

	// Decode 8-bit sRGB RGB channels while preserving linear alpha
	FColor128Linear ToLinear(const FColor32& Color);

	// Expand an 8-bit linear color to floating point without a transfer function
	F_INLINE FColor128Linear ToLinear(const FColor32Linear& Color)
	{
		return FColor128Linear(Color.GetRedF32(), Color.GetGreenF32(), Color.GetBlueF32(), Color.GetAlphaF32());
	}

	// Encode linear RGB channels to floating-point sRGB while preserving linear alpha
	F_INLINE FColor128sRGB ToSRGB(const FColor128Linear& Color)
	{
		return FColor128sRGB(LinearToSRGB(Color.m_R), LinearToSRGB(Color.m_G), LinearToSRGB(Color.m_B), FClamp01(Color.m_A));
	}

	// Encode linear RGB channels to rounded 8-bit sRGB while preserving linear alpha
	F_INLINE FColor32 ToSRGB8(const FColor128Linear& Color)
	{
		const FColor128sRGB Encoded = ToSRGB(Color);
		return FColor32(
			uint8(FClamp(int(Encoded.m_R * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Encoded.m_G * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Encoded.m_B * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Encoded.m_A * 255.0f + 0.5f), 0, 255)));
	}

	// Quantize a floating-point linear color to rounded 8-bit linear channels
	F_INLINE FColor32Linear ToLinear8(const FColor128Linear& Color)
	{
		return FColor32Linear(
			uint8(FClamp(int(Color.m_R * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Color.m_G * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Color.m_B * 255.0f + 0.5f), 0, 255)),
			uint8(FClamp(int(Color.m_A * 255.0f + 0.5f), 0, 255)));
	}
}

// Basic colors
inline constexpr FColor32 F_COLOR_BLACK(0, 0, 0, 255);
inline constexpr FColor32 F_COLOR_GREY(128, 128, 128, 255);
inline constexpr FColor32 F_COLOR_WHITE(255, 255, 255, 255);
inline constexpr FColor32Linear F_COLOR_BLACK_LINEAR(0, 0, 0, 255);
inline constexpr FColor32Linear F_COLOR_GREY_LINEAR(128, 128, 128, 255);
inline constexpr FColor32Linear F_COLOR_WHITE_LINEAR(255, 255, 255, 255);
