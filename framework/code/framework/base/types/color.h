// ----------------------------------------------------------------
// File: color.h
//
// Copyright (c) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/serialize.h>
#include <framework/base/math/vec4.h>

#define F_COLOR_I2F(x) ((x)*(1.0f/255.0f))
#define F_COLOR_F2I(x) uint8((x)*255.0f)
#define F_COLOR_F2IC(x) uint8(FClamp(int((x)*255.0f), 0, 255))

// ----------------------------------------------------------------
// Class:		FColor32
// Description:	32-bit RGBA color representation
// ----------------------------------------------------------------
class FColor32
{
public:
	// Construct a black color
	constexpr FColor32() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	explicit constexpr FColor32(fp32 X) : m_R(F_COLOR_F2I(X)), m_G(F_COLOR_F2I(X)), m_B(F_COLOR_F2I(X)), m_A(F_COLOR_F2I(X)) { }
	// Construct from four RGBA values ranging from 0 to 1
	constexpr FColor32(fp32 R, fp32 G, fp32 B, fp32 A = 1.0f) : m_R(F_COLOR_F2I(R)), m_G(F_COLOR_F2I(G)), m_B(F_COLOR_F2I(B)), m_A(F_COLOR_F2I(A)) { }
	// Construct from a single value ranging from 0 to 255
	explicit constexpr FColor32(uint8 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from a single 32-bit value with 8-bits components in order RGBA
	explicit constexpr FColor32(uint32 c) : m_R(c>>24), m_G((c>>16)&0xFF), m_B((c>>8)&0xFF), m_A(c&0xFF) { }
	// Construct from four RGBA values ranging from 0 to 255
	constexpr FColor32(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from four RGBA values ranging from 0 to 255
	constexpr FColor32(int R, int G, int B, int A = 255) : m_R((uint8)R), m_G((uint8)G), m_B((uint8)B), m_A((uint8)A) { }
	// Construct from another color but with a new alpha ranging from 0 to 1
	constexpr FColor32(const FColor32& RGB, fp32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_F2I(A)) { }
	// Construct from another color but with a new alpha ranging from 0 to 255
	constexpr FColor32(const FColor32& RGB, uint8 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from a 128-bit color class (will saturate)
	FColor32(const class FColor128f& c);
	// Construct from a vec3 ranging from 0 to 1
	constexpr FColor32(const vec3& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(255) { }
	// Construct from a vec4 ranging from 0 to 1
	constexpr FColor32(const vec4& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(F_COLOR_F2IC(v.w)) { }
	// Construct from a ivec3 ranging from 0 to 255
	constexpr FColor32(const ivec3& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A(255) { }
	// Construct from a ivec4 ranging from 0 to 255
	constexpr FColor32(const ivec4& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A((uint8)v.w) { }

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
	constexpr void SetRedF32(fp32 R) { m_R = F_COLOR_F2I(R); }
	// Set green component as a float
	constexpr void SetGreenF32(fp32 G) { m_G = F_COLOR_F2I(G); }
	// Set blue component as a float
	constexpr void SetBlueF32(fp32 B) { m_B = F_COLOR_F2I(B); }
	// Set alpha component as a float
	constexpr void SetAlphaF32(fp32 A) { m_A = F_COLOR_F2I(A); }

	// Returns the red component as a byte
	constexpr uint8 GetRedI8() const { return m_R; }
	// Returns the green component as a byte
	constexpr uint8 GetGreenI8() const { return m_G; }
	// Returns the blue component as a byte
	constexpr uint8 GetBlueI8() const { return m_B; }
	// Returns the alpha component as a byte
	constexpr uint8 GetAlphaI8() const { return m_A; }
	// Returns the red component as a float
	constexpr fp32 GetRedF32() const { return F_COLOR_I2F(m_R); }
	// Returns the green component as a float
	constexpr fp32 GetGreenF32() const { return F_COLOR_I2F(m_G); }
	// Returns the blue component as a float
	constexpr fp32 GetBlueF32() const { return F_COLOR_I2F(m_B); }
	// Returns the alpha component as a float
	constexpr fp32 GetAlphaF32() const { return F_COLOR_I2F(m_A); }
	// Returns a 32-bit integer with RGBA byte order
	constexpr uint32 GetRGBA32() const { return (GetRedI8()<<24) | (GetGreenI8()<<16) | (GetBlueI8()<<8) | GetAlphaI8(); }
	// Returns a 32-bit integer with BGRA byte order
	constexpr uint32 GetBGRA32() const { return (GetBlueI8()<<24) | (GetGreenI8()<<16) | (GetRedI8()<<8) | GetAlphaI8(); }
	// Returns a 32-bit integer with ARGB byte order
	constexpr uint32 GetARGB32() const { return (GetAlphaI8()<<24) | (GetRedI8()<<16) | (GetGreenI8()<<8) | GetBlueI8(); }
	// Returns a 32-bit integer with ABGR byte order
	constexpr uint32 GetABGR32() const { return (GetAlphaI8()<<24) | (GetBlueI8()<<16) | (GetGreenI8()<<8) | GetRedI8(); }

	// Interpolate to destination color
	void LerpTo(const FColor32& DestinationColor, fp32 t)
	{
		m_R = (uint8)FMath::RoundToInt32(FMath::Lerp((fp32)m_R, (fp32)DestinationColor.m_R, t));
		m_G = (uint8)FMath::RoundToInt32(FMath::Lerp((fp32)m_G, (fp32)DestinationColor.m_G, t));
		m_B = (uint8)FMath::RoundToInt32(FMath::Lerp((fp32)m_B, (fp32)DestinationColor.m_B, t));
		m_A = (uint8)FMath::RoundToInt32(FMath::Lerp((fp32)m_A, (fp32)DestinationColor.m_A, t));
	}

	// operator +
	constexpr FColor32 operator + (const FColor32& c) const
	{
		return FColor32(FClamp((int)m_R+c.m_R, 0, 255), FClamp((int)m_G+c.m_G, 0, 255),
						FClamp((int)m_B+c.m_B, 0, 255), FClamp((int)m_A+c.m_A, 0, 255));
	}

	// operator -
	constexpr FColor32 operator - (const FColor32& c) const
	{
		return FColor32(FClamp((int)m_R-c.m_R, 0, 255), FClamp((int)m_G-c.m_G, 0, 255),
						FClamp((int)m_B-c.m_B, 0, 255),	FClamp((int)m_A-c.m_A, 0, 255));
	}

	// operator *
	constexpr FColor32 operator * (const FColor32& c) const
	{
		return FColor32(FClamp((int)m_R*c.m_R/255, 0, 255), FClamp((int)m_G*c.m_G/255, 0, 255),
						FClamp((int)m_B*c.m_B/255, 0, 255), FClamp((int)m_A*c.m_A/255, 0, 255));
	}

	// operator *=
	constexpr void operator *= (const FColor32& c) { *this = *this * c; }
	// operator +=
	constexpr void operator += (const FColor32& c) { *this = *this + c; }
	// operator -=
	constexpr void operator -= (const FColor32& c) { *this = *this - c; }
	// operator ==
	constexpr bool operator == (const FColor32& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	// operator !=
	constexpr bool operator != (const FColor32& c) const { return !(*this == c); }

	// Returns a vec4 with RGBA values
	operator vec4 () const { return vec4(GetRedF32(), GetGreenF32(), GetBlueF32(), GetAlphaF32()); }
	// Returns a vec3 with RGB values
	operator vec3 () const { return vec3(GetRedF32(), GetGreenF32(), GetBlueF32()); }

	// Deserialize
	friend FReader& operator >> (FReader& s, FColor32& c) { return s >> c.m_R >> c.m_G >> c.m_B >> c.m_A; }
	// Serialize
	friend FWriter& operator << (FWriter& s, const FColor32& c) { return s << c.m_R << c.m_G << c.m_B << c.m_A; }

public:
	uint8 m_R;
	uint8 m_G;
	uint8 m_B;
	uint8 m_A;
};

// ----------------------------------------------------------------
// Class:		FColor128f
// Description:	128-bit RGBA floating point color representation
// ----------------------------------------------------------------
class FColor128f
{
public:
	// Construct a black color
	constexpr FColor128f() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	constexpr FColor128f(fp32 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from four RGBA values ranging from 0 to 1
	constexpr FColor128f(fp32 R, fp32 G, fp32 B, fp32 A = 1.0f) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from a single value ranging from 0 to 255
	constexpr FColor128f(uint8 c) : m_R(F_COLOR_I2F(c)), m_G(F_COLOR_I2F(c)), m_B(F_COLOR_I2F(c)), m_A(F_COLOR_I2F(c)) { }
	// Construct from a single value ranging from 0 to 255
	constexpr FColor128f(uint32 c) : m_R(F_COLOR_I2F(c>>24)), m_G(F_COLOR_I2F((c>>16)&0xFF)), m_B(F_COLOR_I2F((c>>8)&0xFF)), m_A(F_COLOR_I2F(c&0xFF)) { }
	// Construct from four RGBA values ranging from 0 to 255
	constexpr FColor128f(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(F_COLOR_I2F(R)), m_G(F_COLOR_I2F(G)), m_B(F_COLOR_I2F(B)), m_A(F_COLOR_I2F(A)) { }
	// Construct from four RGBA values ranging from 0 to 255
	constexpr FColor128f(int R, int G, int B, int A = 255) : m_R(F_COLOR_I2F(R)), m_G(F_COLOR_I2F(G)), m_B(F_COLOR_I2F(B)), m_A(F_COLOR_I2F(A)) { }
	// Construct from another color but with a new alpha ranging from 0 to 1
	constexpr FColor128f(const FColor128f& RGB, fp32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from another color but with a new alpha ranging from 0 to 255
	constexpr FColor128f(const FColor128f& RGB, uint32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_I2F(A)) { }
	// Construct from a 32-bit color class
	constexpr FColor128f(const FColor32& c) : m_R(c.GetRedF32()), m_G(c.GetGreenF32()), m_B(c.GetBlueF32()), m_A(c.GetAlphaF32()) { }
	// Construct from a vec3 ranging from 0 to 1
	constexpr FColor128f(const vec3& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(1.0f) { }
	// Construct from a vec4 ranging from 0 to 1
	constexpr FColor128f(const vec4& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(v.w) { }
	// Construct from a ivec3 ranging from 0 to 255
	constexpr FColor128f(const ivec3& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(1.0f) { }
	// Construct from a ivec4 ranging from 0 to 255
	constexpr FColor128f(const ivec4& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(F_COLOR_I2F(v.w)) { }

	// Gamma correct color
	void GammaCorrection(fp32 Gamma);
	// Clamp RGBA from 0 to 1
	void Saturate();
	// Clamp RGBA from 0 to 1
	FColor128f GetSaturated() const;

	// Make this a white color
	constexpr void SetWhite() { m_R = m_G = m_B = m_A = 1.0f; }
	// Make this a black color
	constexpr void SetBlack() { m_R = m_G = m_B = m_A = 0.0f; }

	// Set red component as a float
	constexpr void SetRedF32(fp32 R) { m_R = R; }
	// Set green component as a float
	constexpr void SetGreenF32(fp32 G) { m_G = G; }
	// Set blue component as a float
	constexpr void SetBlueF32(fp32 B) { m_B = B; }
	// Set alpha component as a float
	constexpr void SetAlphaF32(fp32 A) { m_A = A; }

	// Returns the red component as a byte
	constexpr uint8 GetRedI8() const { return F_COLOR_F2I(m_R); }
	// Returns the green component as a byte
	constexpr uint8 GetGreenI8() const { return F_COLOR_F2I(m_G); }
	// Returns the blue component as a byte
	constexpr uint8 GetBlueI8() const { return F_COLOR_F2I(m_B); }
	// Returns the alpha component as a byte
	constexpr uint8 GetAlphaI8() const { return F_COLOR_F2I(m_A); }
	// Returns the red component as a byte
	constexpr fp32 GetRedF32() const { return m_R; }
	// Returns the green component as a byte
	constexpr fp32 GetGreenF32() const { return m_G; }
	// Returns the blue component as a byte
	constexpr fp32 GetBlueF32() const { return m_B; }
	// Returns the alpha component as a byte
	constexpr fp32 GetAlphaF32() const { return m_A; }
	// Returns a 32-bit integer with RGBA byte order
	constexpr uint32 GetRGBA32() const { return (GetRedI8()<<24) | (GetGreenI8()<<16) | (GetBlueI8()<<8) | GetAlphaI8(); }
	// Returns a 32-bit integer with BGRA byte order
	constexpr uint32 GetBGRA32() const { return (GetBlueI8()<<24) | (GetGreenI8()<<16) | (GetRedI8()<<8) | GetAlphaI8(); }
	// Returns a 32-bit integer with ARGB byte order
	constexpr uint32 GetARGB32() const { return (GetAlphaI8()<<24) | (GetRedI8()<<16) | (GetGreenI8()<<8) | GetBlueI8(); }
	// Returns a 32-bit integer with ABGR byte order
	constexpr uint32 GetABGR32() const { return (GetAlphaI8()<<24) | (GetBlueI8()<<16) | (GetGreenI8()<<8) | GetRedI8(); }

	// operator +
	constexpr FColor128f operator + (const FColor128f& c) const { return FColor128f(m_R+c.m_R, m_G+c.m_G, m_B+c.m_B, m_A+c.m_A); }
	// operator -
	constexpr FColor128f operator - (const FColor128f& c) const { return FColor128f(m_R-c.m_R, m_G-c.m_G, m_B-c.m_B, m_A-c.m_A); }
	// operator *
	constexpr FColor128f operator * (const FColor128f& c) const { return FColor128f(m_R*c.m_R, m_G*c.m_G, m_B*c.m_B, m_A*c.m_A); }
	// operator *
	constexpr FColor128f operator * (fp32 s) const { return FColor128f(m_R*s, m_G*s, m_B*s, m_A*s); }
	// operator /
	constexpr FColor128f operator / (fp32 s) const { return FColor128f(m_R/s, m_G/s, m_B/s, m_A/s); }
	// operator *=
	constexpr void operator *= (fp32 s) { m_R *= s; m_G *= s; m_B *= s; m_A *= s; }
	// operator /=
	constexpr void operator /= (fp32 s) { m_R /= s; m_G /= s; m_B /= s; m_A /= s; }
	// operator *=
	constexpr void operator *= (const FColor128f& c) { m_R *= c.m_R; m_G *= c.m_G; m_B *= c.m_B; m_A *= c.m_A; }
	// operator +=
	constexpr void operator += (const FColor128f& c) { m_R += c.m_R; m_G += c.m_G; m_B += c.m_B; m_A += c.m_A; }
	// operator -=
	constexpr void operator -= (const FColor128f& c) { m_R -= c.m_R; m_G -= c.m_G; m_B -= c.m_B; m_A -= c.m_A; }
	// operator ==
	constexpr bool operator == (const FColor128f& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	// operator !=
	constexpr bool operator != (const FColor128f& c) const { return !(*this == c); }

	// Returns a vec4 with RGBA values
	operator vec4 () const { return vec4(m_R, m_G, m_B, m_A); }
	// Returns a vec3 with RGB values
	constexpr operator vec3 () const { return vec3(m_R, m_G, m_B); }
	// Returns a FColor32
	constexpr operator FColor32 () const { return FColor32(vec4(m_R, m_G, m_B, m_A)); }

	// Deserialize
	friend FReader& operator >> (FReader& s, FColor128f& c) { return s >> c.m_R >> c.m_G >> c.m_B >> c.m_A; }
	// Serialize
	friend FWriter& operator << (FWriter& s, const FColor128f& c) { return s << c.m_R << c.m_G << c.m_B << c.m_A; }

public:
	fp32 m_R;
	fp32 m_G;
	fp32 m_B;
	fp32 m_A;
};

// Basic colors
inline constexpr FColor32 F_COLOR_BLACK(0, 0, 0, 255);
inline constexpr FColor32 F_COLOR_GREY(128, 128, 128, 255);
inline constexpr FColor32 F_COLOR_WHITE(255, 255, 255, 255);

F_ASSERT_STATIC(sizeof(FColor32) == 4);
F_ASSERT_STATIC(sizeof(FColor128f) == 16);
