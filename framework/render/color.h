// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: color.h
//
// Copyright (c) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_COLOR_H
#define FRAMEWORK_COLOR_H

#include <framework/math/vec4.h>

const fp32 COLOR_I2F = 1.0f / 255.0f;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FColor
// Description: Color representation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FColor
{
public:
	// Constructs a black color
	FColor() : m_R(0), m_G(0), m_B(0), m_A(0) { }
	// Construct from a single value ranging from 0 to 1
	FColor(fp32 X) : m_R(X), m_G(X), m_B(X), m_A(X) { }
	// Construct from four RGBA values ranging from 0 to 1
	FColor(fp32 R, fp32 G, fp32 B, fp32 A = 1.0f) : m_R(R), m_G(G), m_B(B), m_A(A) { }
	// Construct from a single value ranging from 0 to 255
	FColor(uint8 X) : m_R(X* COLOR_I2F), m_G(X* COLOR_I2F), m_B(X* COLOR_I2F), m_A(X* COLOR_I2F) { }
	// Construct from a single value ranging from 0 to 255
	FColor(uint32 X) : m_R((X>>24)*COLOR_I2F), m_G(((X>>16)&0xFF)*COLOR_I2F), m_B(((X>>8)&0xFF)*COLOR_I2F), m_A((X&0xFF)*COLOR_I2F) { }
	// Construct from four RGBA values ranging from 0 to 255
	FColor(int R, int G, int B, int A = 255) : m_R(R* COLOR_I2F), m_G(G* COLOR_I2F), m_B(B* COLOR_I2F), m_A(A* COLOR_I2F) { }
	// Construct from a existing color but with a new alpha
	FColor(const FColor& RGB, fp32 A) : m_R(RGB.m_R), m_G(RGB.m_G), m_B(RGB.m_B), m_A(A) { }
	// Construct from a vec3 ranging from 0 to 1
	FColor(const vec3& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(1.0f) { }
	// Construct from a vec3 and a fp32 ranging from 0 to 1
	FColor(const vec3& v, fp32 a) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(a) { }
	// Construct from a vec4 ranging from 0 to 1
	FColor(const vec4& v) : m_R(v.x), m_G(v.y), m_B(v.z), m_A(v.w) { }
	// Construct from a ivec3 ranging from 0 to 255
	FColor(const ivec3& v) : m_R(v.x* COLOR_I2F), m_G(v.y* COLOR_I2F), m_B(v.z* COLOR_I2F), m_A(1.0f) { }
	// Construct from a ivec3 and an int ranging from 0 to 255
	FColor(const ivec3& v, int a) : m_R(v.x* COLOR_I2F), m_G(v.y* COLOR_I2F), m_B(v.z* COLOR_I2F), m_A(a* COLOR_I2F) { }
	// Construct from a ivec4 ranging from 0 to 255
	FColor(const ivec4& v) : m_R(v.x* COLOR_I2F), m_G(v.y* COLOR_I2F), m_B(v.z* COLOR_I2F), m_A(v.w* COLOR_I2F) { }

	// Make this a white color
	void SetWhite() { m_R = m_G = m_B = m_A = 1.0f; }
	// Make this a black color
	void SetBlack() { m_R = m_G = m_B = m_A = 0.0f; }
	// Clamp RGBA from 0 to 1
	void Saturate();
	// Clamp RGBA from 0 to 1
	FColor GetSaturated() const;
	// Gamma correct color
	void GammaCorrection(fp32 Gamma);

	void SetRi(int R) { m_R = R*COLOR_I2F; }
	void SetGi(int G) { m_G = G*COLOR_I2F; }
	void SetBi(int B) { m_B = B*COLOR_I2F; }
	void SetAi(int A) { m_A = A*COLOR_I2F; }
	void SetRf(fp32 R) { m_R = R; }
	void SetGf(fp32 G) { m_G = G; }
	void SetBf(fp32 B) { m_B = B; }
	void SetAf(fp32 A) { m_A = A; }

	fp32 GetRf() const { return m_R; }
	fp32 GetGf() const { return m_G; }
	fp32 GetBf() const { return m_B; }
	fp32 GetAf() const { return m_A; }
	int  GetRi() const { return int(m_R*255); }
	int  GetGi() const { return int(m_G*255); }
	int  GetBi() const { return int(m_B*255); }
	int  GetAi() const { return int(m_A*255); }

	uint32 GetRGBA32() const { return (GetRi()<<24) | (GetGi()<<16) | (GetBi()<<8) | GetAi(); }
	uint32 GetBGRA32() const { return (GetBi()<<24) | (GetGi()<<16) | (GetRi()<<8) | GetAi(); }
	uint32 GetARGB32() const { return (GetAi()<<24) | (GetRi()<<16) | (GetGi()<<8) | GetBi(); }
	uint32 GetABGR32() const { return (GetAi()<<24) | (GetBi()<<16) | (GetGi()<<8) | GetRi(); }

	FColor operator + (const FColor& c) const { return FColor(m_R+c.m_R, m_G+c.m_G, m_B+c.m_B, m_A+c.m_A); }
	FColor operator - (const FColor& c) const { return FColor(m_R-c.m_R, m_G-c.m_G, m_B-c.m_B, m_A-c.m_A); }
	FColor operator * (const FColor& c) const { return FColor(m_R*c.m_R, m_G*c.m_G, m_B*c.m_B, m_A*c.m_A); }

	void operator *= (fp32 s) { m_R *= s; m_G *= s; m_B *= s; m_A *= s; }
	void operator /= (fp32 s) { m_R /= s; m_G /= s; m_B /= s; m_A /= s; }
	void operator *= (const FColor& c) { m_R *= c.m_R; m_G *= c.m_G; m_B *= c.m_B; m_A *= c.m_A; }
	void operator += (const FColor& c) { m_R += c.m_R; m_G += c.m_G; m_B += c.m_B; m_A += c.m_A; }
	void operator -= (const FColor& c) { m_R -= c.m_R; m_G -= c.m_G; m_B -= c.m_B; m_A -= c.m_A; }
	bool operator == (const FColor& c) const { return m_R == c.m_R && m_G == c.m_G && m_B == c.m_B && m_A == c.m_A; }
	bool operator != (const FColor& c) const { return !(*this == c); }

	operator vec4 () const { return vec4(m_R, m_G, m_B, m_A); }
	operator vec3 () const { return vec3(m_R, m_G, m_B); }

public:
	union
	{
		struct
		{
			fp32 m_R;
			fp32 m_G;
			fp32 m_B;
			fp32 m_A;
		};

		fp32 m_RGBA[4];
	};
};

// Basic colors
const FColor F_COLOR_BLACK(0, 0, 0, 255);
const FColor F_COLOR_GREY(128, 128, 128, 255);
const FColor F_COLOR_WHITE(255, 255, 255, 255);

#endif