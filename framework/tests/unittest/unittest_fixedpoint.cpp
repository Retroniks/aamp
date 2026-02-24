// ----------------------------------------------------------------
// File: unittest_fixedpoint.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/types/fix.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Construction
// Description:	Test construction and conversion
// ----------------------------------------------------------------
static int TestFixedPoint_Construction()
{
	// fix32: Integer construction
	fix32 a(5);
	if (a.x != (5 << 16))
		return __LINE__;
	if ((int32)a != 5)
		return __LINE__;

	// fix32: Float construction
	fix32 b(3.5f);
	fp32 bf = (fp32)b;
	if (FMath::Abs(bf - 3.5f) > 0.001f)
		return __LINE__;

	// fix32: Double construction
	fix32 c(2.25);
	fp64 cd = (fp64)c;
	if (FMath::Abs(cd - 2.25) > 0.001)
		return __LINE__;

	// fix32: Copy construction
	fix32 d(a);
	if (d.x != a.x)
		return __LINE__;

	// fix16: Test smaller type
	fix16 e(int16(10));
	if ((int16)e != 10)
		return __LINE__;

	// fix64: Test larger type
	fix64 f(int64(100));
	if ((int64)f != 100)
		return __LINE__;

	// Unsigned variants
	ufix32 g(5u);
	if ((uint32)g != 5u)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Arithmetic
// Description:	Test arithmetic operators
// ----------------------------------------------------------------
static int TestFixedPoint_Arithmetic()
{
	// Addition
	fix32 a(5);
	fix32 b(3);
	fix32 c = a + b;
	if ((int32)c != 8)
		return __LINE__;

	// Subtraction
	fix32 d = a - b;
	if ((int32)d != 2)
		return __LINE__;

	// Multiplication
	fix32 e(4);
	fix32 f(2);
	fix32 g = e * f;
	if ((int32)g != 8)
		return __LINE__;

	// Division
	fix32 h(10);
	fix32 i(2);
	fix32 j = h / i;
	if ((int32)j != 5)
		return __LINE__;

	// Fractional multiplication
	fix32 k(2.5f);
	fix32 l(4.0f);
	fix32 m = k * l;
	fp32 mf = (fp32)m;
	if (FMath::Abs(mf - 10.0f) > 0.01f)
		return __LINE__;

	// Fractional division
	fix32 n(7.5f);
	fix32 o(2.5f);
	fix32 p = n / o;
	fp32 pf = (fp32)p;
	if (FMath::Abs(pf - 3.0f) > 0.01f)
		return __LINE__;

	// Negation
	fix32 q(5);
	fix32 r = -q;
	if ((int32)r != -5)
		return __LINE__;

	// Mixed int/fixed operations
	fix32 s(10);
	fix32 t = s + 5;
	if ((int32)t != 15)
		return __LINE__;

	fix32 u = s - 3;
	if ((int32)u != 7)
		return __LINE__;

	fix32 v = s * 2;
	if ((int32)v != 20)
		return __LINE__;

	fix32 w = s / 2;
	if ((int32)w != 5)
		return __LINE__;

	// Reversed int/fixed operations (friend operators)
	fix32 x = 5 + s;
	if ((int32)x != 15)
		return __LINE__;

	fix32 y = 20 - s;
	if ((int32)y != 10)
		return __LINE__;

	fix32 z = 3 * s;
	if ((int32)z != 30)
		return __LINE__;

	fix32 aa = 100 / s;
	if ((int32)aa != 10)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_CompoundAssignment
// Description:	Test compound assignment operators
// ----------------------------------------------------------------
static int TestFixedPoint_CompoundAssignment()
{
	// Addition assignment
	fix32 a(5);
	a += fix32(3);
	if ((int32)a != 8)
		return __LINE__;

	// Subtraction assignment
	fix32 b(10);
	b -= fix32(4);
	if ((int32)b != 6)
		return __LINE__;

	// Multiplication assignment
	fix32 c(3);
	c *= fix32(4);
	if ((int32)c != 12)
		return __LINE__;

	// Division assignment
	fix32 d(20);
	d /= fix32(5);
	if ((int32)d != 4)
		return __LINE__;

	// Integer compound operations
	fix32 e(10);
	e += 5;
	if ((int32)e != 15)
		return __LINE__;

	fix32 f(10);
	f -= 3;
	if ((int32)f != 7)
		return __LINE__;

	fix32 g(5);
	g *= 3;
	if ((int32)g != 15)
		return __LINE__;

	fix32 h(20);
	h /= 4;
	if ((int32)h != 5)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Comparison
// Description:	Test comparison operators
// ----------------------------------------------------------------
static int TestFixedPoint_Comparison()
{
	fix32 a(5);
	fix32 b(10);
	fix32 c(5);

	// Equality
	if (!(a == c))
		return __LINE__;
	if (a == b)
		return __LINE__;

	// Inequality
	if (!(a != b))
		return __LINE__;
	if (a != c)
		return __LINE__;

	// Less than
	if (!(a < b))
		return __LINE__;
	if (b < a)
		return __LINE__;

	// Less than or equal
	if (!(a <= b))
		return __LINE__;
	if (!(a <= c))
		return __LINE__;
	if (b <= a)
		return __LINE__;

	// Greater than
	if (!(b > a))
		return __LINE__;
	if (a > b)
		return __LINE__;

	// Greater than or equal
	if (!(b >= a))
		return __LINE__;
	if (!(a >= c))
		return __LINE__;
	if (a >= b)
		return __LINE__;

	// Negative comparisons
	fix32 d(-5);
	fix32 e(5);
	if (!(d < e))
		return __LINE__;
	if (!(e > d))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Shifts
// Description:	Test shift operators
// ----------------------------------------------------------------
static int TestFixedPoint_Shifts()
{
	// Left shift
	fix32 a(5);
	fix32 b = a << 1;
	if ((int32)b != 10)
		return __LINE__;

	// Right shift
	fix32 c(20);
	fix32 d = c >> 1;
	if ((int32)d != 10)
		return __LINE__;

	// Compound left shift
	fix32 e(3);
	e <<= 2;
	if ((int32)e != 12)
		return __LINE__;

	// Compound right shift
	fix32 f(16);
	f >>= 2;
	if ((int32)f != 4)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_FMathFunctions
// Description:	Test FMath functions for fixed-point
// ----------------------------------------------------------------
static int TestFixedPoint_FMathFunctions()
{
	// Abs
	fix32 a(-5);
	fix32 b = FMath::Abs(a);
	if ((int32)b != 5)
		return __LINE__;

	fix32 c(7);
	fix32 d = FMath::Abs(c);
	if ((int32)d != 7)
		return __LINE__;

	// Sign
	fix32 e(-10);
	fix32 f = FMath::Sign(e);
	if ((int32)f != -1)
		return __LINE__;

	fix32 g(10);
	fix32 h = FMath::Sign(g);
	if ((int32)h != 1)
		return __LINE__;

	// Trunc
	fix32 i(5.75f);
	fix32 j = FMath::Trunc(i);
	if ((int32)j != 5)
		return __LINE__;

	fix32 k(-5.75f);
	fix32 l = FMath::Trunc(k);
	if ((int32)l != -5)
		return __LINE__;

	// Frac
	fix32 m(5.75f);
	fix32 n = FMath::Frac(m);
	fp32 nf = (fp32)n;
	if (FMath::Abs(nf - 0.75f) > 0.01f)
		return __LINE__;

	fix32 o(-5.25f);
	fix32 p = FMath::Frac(o);
	fp32 pf = (fp32)p;
	if (FMath::Abs(pf - (-0.25f)) > 0.01f)
		return __LINE__;

	// Floor
	fix32 q(5.9f);
	fix32 r = FMath::Floor(q);
	if ((int32)r != 5)
		return __LINE__;

	fix32 s(-5.1f);
	fix32 t = FMath::Floor(s);
	if ((int32)t != -6)
		return __LINE__;

	// Ceil
	fix32 u(5.1f);
	fix32 v = FMath::Ceil(u);
	if ((int32)v != 6)
		return __LINE__;

	fix32 w(-5.9f);
	fix32 x = FMath::Ceil(w);
	if ((int32)x != -5)
		return __LINE__;

	// Round
	fix32 y(5.4f);
	fix32 z = FMath::Round(y);
	if ((int32)z != 5)
		return __LINE__;

	fix32 aa(5.6f);
	fix32 bb = FMath::Round(aa);
	if ((int32)bb != 6)
		return __LINE__;

	fix32 cc(-5.4f);
	fix32 dd = FMath::Round(cc);
	if ((int32)dd != -5)
		return __LINE__;

	fix32 ee(-5.6f);
	fix32 ff = FMath::Round(ee);
	if ((int32)ff != -6)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Precision
// Description:	Test fixed-point precision characteristics
// ----------------------------------------------------------------
static int TestFixedPoint_Precision()
{
	// fix16: 8 fractional bits (1/256 precision)
	fix16 a(0.5f);
	fp32 af = (fp32)a;
	if (FMath::Abs(af - 0.5f) > 0.01f)
		return __LINE__;

	fix16 b(0.25f);
	fp32 bf = (fp32)b;
	if (FMath::Abs(bf - 0.25f) > 0.01f)
		return __LINE__;

	// fix32: 16 fractional bits (1/65536 precision)
	fix32 c(0.5f);
	fp32 cf = (fp32)c;
	if (FMath::Abs(cf - 0.5f) > 0.0001f)
		return __LINE__;

	fix32 d(0.0001f);
	fp32 df = (fp32)d;
	if (FMath::Abs(df - 0.0001f) > 0.00005f)
		return __LINE__;

	// fix64: 32 fractional bits (very high precision)
	fix64 e(0.5);
	fp64 ef = (fp64)e;
	if (FMath::Abs(ef - 0.5) > 0.00001)
		return __LINE__;

	// Test smallest representable value (1 ULP = 1/65536 for fix32)
	fix32 f(0.0f);
	f.x = 1;  // Set raw to 1 ULP
	fp32 ff = (fp32)f;
	if (FMath::Abs(ff - (1.0f / 65536.0f)) > 0.00001f)
		return __LINE__;
	if (ff == 0.0f)  // Must be non-zero
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_TypeConversion
// Description:	Test conversion between different fixed-point types
// ----------------------------------------------------------------
static int TestFixedPoint_TypeConversion()
{
	// fix16 to fix32
	fix16 a(int16(5));
	fix32 b(a);
	if ((int32)b != 5)
		return __LINE__;

	// fix32 to fix16
	fix32 c(10);
	fix16 d(c);
	if ((int16)d != 10)
		return __LINE__;

	// fix32 to fix64
	fix32 e(15);
	fix64 f(e);
	if ((int64)f != 15)
		return __LINE__;

	// fix64 to fix32
	fix64 g(int64(20));
	fix32 h(g);
	if ((int32)h != 20)
		return __LINE__;

	// Test fractional conversion (higher to lower precision)
	fix32 i(3.5f);
	fix16 j(i);
	fp32 jf = (fp32)j;
	if (FMath::Abs(jf - 3.5f) > 0.01f)
		return __LINE__;

	// Test fractional conversion (lower to higher precision)
	fix16 k(2.75f);
	fix32 l(k);
	fp32 lf = (fp32)l;
	if (FMath::Abs(lf - 2.75f) > 0.01f)
		return __LINE__;

	// Unsigned cross-type conversion
	ufix16 m(uint16(7));
	ufix32 n(m);
	if ((uint32)n != 7u)
		return __LINE__;

	ufix32 o(12u);
	ufix16 p(o);
	if ((uint16)p != 12u)
		return __LINE__;

	// Same fraction bits, different storage sizes
	fix32 q(42);
	fix64 r(q);
	if ((int64)r != 42)
		return __LINE__;

	fix64 s(int64(99));
	fix32 t(s);
	if ((int32)t != 99)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_UnsignedTypes
// Description:	Test unsigned fixed-point types
// ----------------------------------------------------------------
static int TestFixedPoint_UnsignedTypes()
{
	// Construction
	ufix32 a(5u);
	if ((uint32)a != 5u)
		return __LINE__;

	// Arithmetic
	ufix32 b(10u);
	ufix32 c(3u);
	ufix32 d = b + c;
	if ((uint32)d != 13u)
		return __LINE__;

	ufix32 e = b - c;
	if ((uint32)e != 7u)
		return __LINE__;

	ufix32 f = b * c;
	if ((uint32)f != 30u)
		return __LINE__;

	ufix32 g = b / c;
	if ((uint32)g != 3u)
		return __LINE__;

	// Comparison
	ufix32 h(5u);
	ufix32 i(10u);
	if (!(h < i))
		return __LINE__;
	if (!(i > h))
		return __LINE__;

	// FMath functions
	ufix32 j(7u);
	ufix32 k = FMath::Abs(j);
	if ((uint32)k != 7u)
		return __LINE__;

	ufix32 l = FMath::Sign(j);
	if ((uint32)l != 1u)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_Constants
// Description:	Test static constants
// ----------------------------------------------------------------
static int TestFixedPoint_Constants()
{
	// fix32 constants (16 fraction bits)
	if (fix32::FRACTION_BITS != 16)
		return __LINE__;
	if (fix32::ONE != (1 << 16))
		return __LINE__;
	if (fix32::HALF != (1 << 15))
		return __LINE__;
	if (fix32::NEGATIVE_ONE != fix32::INTEGER_MASK)
		return __LINE__;
	if (fix32::FRACTION_MASK != ((1 << 16) - 1))
		return __LINE__;
	if (fix32::INTEGER_MASK != ~((1 << 16) - 1))
		return __LINE__;

	// fix16 constants (8 fraction bits)
	if (fix16::FRACTION_BITS != 8)
		return __LINE__;
	if (fix16::ONE != (1 << 8))
		return __LINE__;
	if (fix16::HALF != (1 << 7))
		return __LINE__;

	// Unsigned constants
	if (ufix32::FRACTION_BITS != 16)
		return __LINE__;
	if (ufix32::ONE != (1u << 16))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFixedPoint_EdgeCases
// Description:	Test edge cases and boundary conditions
// ----------------------------------------------------------------
static int TestFixedPoint_EdgeCases()
{
	// Zero
	fix32 a(0);
	if ((int32)a != 0)
		return __LINE__;

	fix32 b(0.0f);
	if ((int32)b != 0)
		return __LINE__;

	// Negative zero handling
	fix32 c(-0.0f);
	if ((int32)c != 0)
		return __LINE__;

	// One
	fix32 d(1);
	if (d.x != fix32::ONE)
		return __LINE__;

	// Negative one
	fix32 e(-1);
	if (e.x != fix32::NEGATIVE_ONE)
		return __LINE__;

	// Division by integer
	fix32 f(10);
	fix32 g = f / 2;
	if ((int32)g != 5)
		return __LINE__;

	// Integer divided by fixed-point
	fix32 h(2);
	fix32 i = 10 / h;
	if ((int32)i != 5)
		return __LINE__;

	// Very small fractional values
	fix32 j(0.001f);
	fp32 jf = (fp32)j;
	if (FMath::Abs(jf - 0.001f) > 0.001f)
		return __LINE__;

	// Multiple operations
	fix32 k(2.5f);
	fix32 l(3.0f);
	fix32 m(1.5f);
	fix32 n = (k + l) * m;
	fp32 nf = (fp32)n;
	if (FMath::Abs(nf - 8.25f) > 0.01f)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FixedPoint
// Description:	Main fixed-point unit test runner
// ----------------------------------------------------------------
static int FUnitTest_FixedPoint()
{
	int Result = 0;

	Result = TestFixedPoint_Construction();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_Arithmetic();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_CompoundAssignment();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_Comparison();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_Shifts();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_FMathFunctions();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_Precision();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_TypeConversion();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_UnsignedTypes();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_Constants();
	if (Result != 0)
		return Result;

	Result = TestFixedPoint_EdgeCases();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FFixedPoint", FUnitTest_FixedPoint);
