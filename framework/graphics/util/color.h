// ----------------------------------------------------------------
// File: color.h
//
// Copyright (c) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec4.h>

#define F_COLOR_I2F(x) ((x)*(1.0f/255.0f))
#define F_COLOR_F2I(x) uint8((x)*255.0f)
#define F_COLOR_F2IC(x) uint8(FClamp(int((x)*255.0f), 0, 255))

// ----------------------------------------------------------------
// Class:		FColor32
// Description: 32-bit color representation
// ----------------------------------------------------------------
class FColor32
{
public:
	// Constructs a black color
	FColor32() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	FColor32(fp32 X) { m_R = m_G = m_B = m_A = F_COLOR_F2I(X); }
	// Construct from four RGBA values ranging from 0 to 1
	FColor32(fp32 R, fp32 G, fp32 B, fp32 A = 1.0f) : m_R(F_COLOR_F2I(R)), m_G(F_COLOR_F2I(G)), m_B(F_COLOR_F2I(B)), m_A(F_COLOR_F2I(A)) { }
	// Construct from a single value ranging from 0 to 255
	FColor32(uint8 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from a single value ranging from 0 to 255
	FColor32(uint32 c) : m_R(c>>24), m_G((c>>16)&0xFF), m_B((c>>8)&0xFF), m_A(c&0xF) { }
	// Construct from four RGBA values ranging from 0 to 255
	FColor32(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from four RGBA values ranging from 0 to 255
	FColor32(int R, int G, int B, int A = 255) : m_R((uint8)R), m_G((uint8)G), m_B((uint8)B), m_A((uint8)A) { }
	// Construct from a existing color but with a new alpha from 0 to 1
	FColor32(const FColor32& RGB, fp32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_F2I(A)) { }
	// Construct from a existing color but with a new alpha from 0 to 255
	FColor32(const FColor32& RGB, uint8 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from a existing color but with a new alpha from 0 to 255
	FColor32(const class FColor128f& c);
	// Construct from a vec3 ranging from 0 to 1
	FColor32(const vec3& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(255) { }
	// Construct from a vec4 ranging from 0 to 1
	FColor32(const vec4& v) : m_R(F_COLOR_F2IC(v.x)), m_G(F_COLOR_F2IC(v.y)), m_B(F_COLOR_F2IC(v.z)), m_A(F_COLOR_F2IC(v.w)) { }
	// Construct from a ivec3 ranging from 0 to 255
	FColor32(const ivec3& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A(255) { }
	// Construct from a ivec4 ranging from 0 to 255
	FColor32(const ivec4& v) : m_R((uint8)v.x), m_G((uint8)v.y), m_B((uint8)v.z), m_A((uint8)v.w) { }

	// Make this a white color
	void SetWhite() { m_R = m_G = m_B = m_A = 255; }
	// Make this a black color
	void SetBlack() { m_R = m_G = m_B = 0; m_A = 255; }

	void SetR(uint8 R) { m_R = R; }
	void SetG(uint8 G) { m_G = G; }
	void SetB(uint8 B) { m_B = B; }
	void SetA(uint8 A) { m_A = A; }
	void SetRf(fp32 R) { m_R = F_COLOR_F2I(R); }
	void SetGf(fp32 G) { m_G = F_COLOR_F2I(G); }
	void SetBf(fp32 B) { m_B = F_COLOR_F2I(B); }
	void SetAf(fp32 A) { m_A = F_COLOR_F2I(A); }

	uint8 GetR() const { return m_R; }
	uint8 GetG() const { return m_G; }
	uint8 GetB() const { return m_B; }
	uint8 GetA() const { return m_A; }
	fp32 GetRf() const { return F_COLOR_I2F(m_R); }
	fp32 GetGf() const { return F_COLOR_I2F(m_G); }
	fp32 GetBf() const { return F_COLOR_I2F(m_B); }
	fp32 GetAf() const { return F_COLOR_I2F(m_A); }

	uint32 GetRGBA32() const { return (GetR()<<24) | (GetG()<<16) | (GetB()<<8) | GetA(); }
	uint32 GetBGRA32() const { return (GetB()<<24) | (GetG()<<16) | (GetR()<<8) | GetA(); }
	uint32 GetARGB32() const { return (GetA()<<24) | (GetR()<<16) | (GetG()<<8) | GetB(); }
	uint32 GetABGR32() const { return (GetA()<<24) | (GetB()<<16) | (GetG()<<8) | GetR(); }

	FColor32 operator + (const FColor32& c) const
	{
		return FColor32(
			FClamp((int)m_R+c.m_R, 0, 255),
			FClamp((int)m_G+c.m_G, 0, 255),
			FClamp((int)m_B+c.m_B, 0, 255),
			FClamp((int)m_A+c.m_A, 0, 255));
	}

	FColor32 operator - (const FColor32& c) const
	{
		return FColor32(
			FClamp((int)m_R-c.m_R, 0, 255),
			FClamp((int)m_G-c.m_G, 0, 255),
			FClamp((int)m_B-c.m_B, 0, 255),
			FClamp((int)m_A-c.m_A, 0, 255));
	}

	FColor32 operator * (const FColor32& c) const
	{
		return FColor32(
			FClamp((int)m_R*c.m_R/255, 0, 255),
			FClamp((int)m_G*c.m_G/255, 0, 255),
			FClamp((int)m_B*c.m_B/255, 0, 255),
			FClamp((int)m_A*c.m_A/255, 0, 255));
	}

	void operator *= (fp32 s)
	{
		m_R = (uint8)FClamp(int(m_R*s), 0, 255);
		m_G = (uint8)FClamp(int(m_G*s), 0, 255);
		m_B = (uint8)FClamp(int(m_B*s), 0, 255);
		m_A = (uint8)FClamp(int(m_A*s), 0, 255);
	}
	
	void operator *= (const FColor32& c) { *this = *this * c; }
	void operator += (const FColor32& c) { *this = *this + c; }
	void operator -= (const FColor32& c) { *this = *this - c; }
	bool operator == (const FColor32& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	bool operator != (const FColor32& c) const { return !(*this == c); }

	operator vec4 () const { return vec4(GetRf(), GetGf(), GetBf(), GetAf()); }
	operator vec3 () const { return vec3(GetRf(), GetGf(), GetBf()); }

public:
	uint8 m_B;
	uint8 m_G;
	uint8 m_R;
	uint8 m_A;
};

// ----------------------------------------------------------------
// Class:		FColor128f
// Description: 128-bit floating point color representation
// ----------------------------------------------------------------
class FColor128f
{
public:
	// Constructs a black color
	FColor128f() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	FColor128f(fp32 c) : m_R(c), m_G(c), m_B(c), m_A(c) { }
	// Construct from four RGBA values ranging from 0 to 1
	FColor128f(fp32 R, fp32 G, fp32 B, fp32 A = 1.0f) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from a single value ranging from 0 to 255
	FColor128f(uint8 c) { m_R = m_G = m_B = m_A = F_COLOR_I2F(c); }
	// Construct from a single value ranging from 0 to 255
	FColor128f(uint32 c) : m_R(F_COLOR_I2F(c>>24)), m_G(F_COLOR_I2F((c>>16)&0xFF)), m_B(F_COLOR_I2F((c>>8)&0xFF)), m_A(F_COLOR_I2F(c&0xFF)) { }
	// Construct from four RGBA values ranging from 0 to 255
	FColor128f(uint8 R, uint8 G, uint8 B, uint8 A = 255) : m_R(F_COLOR_I2F(R)), m_G(F_COLOR_I2F(G)), m_B(F_COLOR_I2F(B)), m_A(F_COLOR_I2F(A)) { }
	// Construct from four RGBA values ranging from 0 to 255
	FColor128f(int R, int G, int B, int A = 255) : m_R(F_COLOR_I2F(R)), m_G(F_COLOR_I2F(G)), m_B(F_COLOR_I2F(B)), m_A(F_COLOR_I2F(A)) { }
	// Construct from a existing color but with a new alpha from 0 - 1
	FColor128f(const FColor128f& RGB, fp32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from a existing color but with a new alpha from 0 - 255
	FColor128f(const FColor128f& RGB, uint32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(F_COLOR_I2F(A)) { }
	// Construct from a existing 32-bit color
	FColor128f(const FColor32& c) : m_R(c.GetRf()), m_G(c.GetGf()), m_B(c.GetBf()), m_A(c.GetAf()) { }
	// Construct from a vec3 ranging from 0 to 1
	FColor128f(const vec3& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(1.0f) { }
	// Construct from a vec4 ranging from 0 to 1
	FColor128f(const vec4& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(v.w) { }
	// Construct from a ivec3 ranging from 0 to 255
	FColor128f(const ivec3& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(1.0f) { }
	// Construct from a ivec4 ranging from 0 to 255
	FColor128f(const ivec4& v) : m_R(F_COLOR_I2F(v.x)), m_G(F_COLOR_I2F(v.y)), m_B(F_COLOR_I2F(v.z)), m_A(F_COLOR_I2F(v.w)) { }

	// Make this a white color
	void SetWhite() { m_R = m_G = m_B = m_A = 1.0f; }
	// Make this a black color
	void SetBlack() { m_R = m_G = m_B = m_A = 0.0f; }
	// Clamp RGBA from 0 to 1
	void Saturate();
	// Clamp RGBA from 0 to 1
	FColor128f GetSaturated() const;
	// Gamma correct color
	void GammaCorrection(fp32 Gamma);

	void SetR(int R) { m_R = F_COLOR_I2F(R); }
	void SetG(int G) { m_G = F_COLOR_I2F(G); }
	void SetB(int B) { m_B = F_COLOR_I2F(B); }
	void SetA(int A) { m_A = F_COLOR_I2F(A); }
	void SetRf(fp32 R) { m_R = R; }
	void SetGf(fp32 G) { m_G = G; }
	void SetBf(fp32 B) { m_B = B; }
	void SetAf(fp32 A) { m_A = A; }

	int GetR() const { return F_COLOR_F2I(m_R); }
	int GetG() const { return F_COLOR_F2I(m_G); }
	int GetB() const { return F_COLOR_F2I(m_B); }
	int GetA() const { return F_COLOR_F2I(m_A); }
	fp32 GetRf() const { return m_R; }
	fp32 GetGf() const { return m_G; }
	fp32 GetBf() const { return m_B; }
	fp32 GetAf() const { return m_A; }

	uint32 GetRGBA32() const { return (GetR()<<24) | (GetG()<<16) | (GetB()<<8) | GetA(); }
	uint32 GetBGRA32() const { return (GetB()<<24) | (GetG()<<16) | (GetR()<<8) | GetA(); }
	uint32 GetARGB32() const { return (GetA()<<24) | (GetR()<<16) | (GetG()<<8) | GetB(); }
	uint32 GetABGR32() const { return (GetA()<<24) | (GetB()<<16) | (GetG()<<8) | GetR(); }

	FColor128f operator + (const FColor128f& c) const { return FColor128f(m_R+c.m_R, m_G+c.m_G, m_B+c.m_B, m_A+c.m_A); }
	FColor128f operator - (const FColor128f& c) const { return FColor128f(m_R-c.m_R, m_G-c.m_G, m_B-c.m_B, m_A-c.m_A); }
	FColor128f operator * (const FColor128f& c) const { return FColor128f(m_R*c.m_R, m_G*c.m_G, m_B*c.m_B, m_A*c.m_A); }

	void operator *= (fp32 s) { m_R *= s; m_G *= s; m_B *= s; m_A *= s; }
	void operator *= (const FColor128f& c) { m_R *= c.m_R; m_G *= c.m_G; m_B *= c.m_B; m_A *= c.m_A; }
	void operator += (const FColor128f& c) { m_R += c.m_R; m_G += c.m_G; m_B += c.m_B; m_A += c.m_A; }
	void operator -= (const FColor128f& c) { m_R -= c.m_R; m_G -= c.m_G; m_B -= c.m_B; m_A -= c.m_A; }
	bool operator == (const FColor128f& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	bool operator != (const FColor128f& c) const { return !(*this == c); }

	operator vec4 () const { return vec4(GetRf(), GetGf(), GetBf(), GetAf()); }
	operator vec3 () const { return vec3(GetRf(), GetGf(), GetBf()); }

public:
	fp32 m_R;
	fp32 m_G;
	fp32 m_B;
	fp32 m_A;
};

// Basic colors
const FColor32 F_COLOR_BLACK(0, 0, 0, 255);
const FColor32 F_COLOR_GREY(128, 128, 128, 255);
const FColor32 F_COLOR_WHITE(255, 255, 255, 255);

F_ASSERT_STATIC(sizeof(FColor32) == 4);
F_ASSERT_STATIC(sizeof(FColor128f) == 16);
