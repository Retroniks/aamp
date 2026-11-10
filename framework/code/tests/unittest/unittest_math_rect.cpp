// ----------------------------------------------------------------
// File: unittest_math_rect.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/rect.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFRect
// Description:	Test construction, geometry, mutation and alignment for each rectangle type
// ----------------------------------------------------------------
template <typename T>
static int TestFRect()
{
	using LRect = FRect<T>;
	using LVec2 = FVector2<T>;

	// Construction and accessors
	LRect Rect;
	if (Rect.IsValid() || Rect.GetWidth() != 0 || Rect.GetHeight() != 0)
		return __LINE__;
	if (Rect.GetLeft() != FNumericLimits<T>::GetMax() || Rect.GetTop() != FNumericLimits<T>::GetMax() ||
		Rect.GetRight() != FNumericLimits<T>::GetMin() || Rect.GetBottom() != FNumericLimits<T>::GetMin())
		return __LINE__;

	const LRect Original(-10, -20, 30, 40);
	if (Original.GetLeft() != -10 || Original.GetTop() != -20 || Original.GetRight() != 30 || Original.GetBottom() != 40)
		return __LINE__;
	if (Original.GetWidth() != 40 || Original.GetHeight() != 60 || Original.GetDimensions() != LVec2(40, 60))
		return __LINE__;
	if (Original.GetTopLeftPosition() != LVec2(-10, -20) || Original.GetBottomRightPosition() != LVec2(30, 40))
		return __LINE__;
	if (!Original.IsValid())
		return __LINE__;

	LRect Copy(Original);
	if (!(Copy == Original) || Copy != Original)
		return __LINE__;
	Rect = Original;
	if (Rect != Original)
		return __LINE__;

	if (LRect::PositionConstruct(LVec2(-10, -20), LVec2(30, 40)) != Original ||
		LRect::PositionConstruct(-10, -20, 30, 40) != Original)
		return __LINE__;
	if (LRect::SizeConstruct(LVec2(40, 60)) != LRect(0, 0, 40, 60) ||
		LRect::SizeConstruct(40, 60) != LRect(0, 0, 40, 60))
		return __LINE__;
	if (LRect::SizeConstruct(LVec2(-10, -20), LVec2(40, 60)) != Original ||
		LRect::SizeConstruct(-10, -20, 40, 60) != Original)
		return __LINE__;
	if (LRect::SizeConstruct(0, 10).IsValid() || LRect::SizeConstruct(-10, 20).IsValid())
		return __LINE__;

	// Each edge participates in equality
	const LRect Different[] = {
		LRect(-9, -20, 30, 40), LRect(-10, -19, 30, 40),
		LRect(-10, -20, 31, 40), LRect(-10, -20, 30, 41),
	};
	for (const LRect& Other : Different)
	{
		if (Original == Other || !(Original != Other))
			return __LINE__;
	}

	// Empty and inverted dimensions are clamped independently
	const LRect Empty[] = {
		LRect(0, 0, 0, 10), LRect(0, 0, 10, 0), LRect(0, 0, 0, 0),
		LRect(10, 0, 0, 10), LRect(0, 10, 10, 0), LRect(10, 10, 0, 0),
	};
	const LVec2 EmptyDimensions[] = {
		LVec2(0, 10), LVec2(10, 0), LVec2(0, 0),
		LVec2(0, 10), LVec2(10, 0), LVec2(0, 0),
	};
	for (int i = 0; i < 6; ++i)
	{
		if (Empty[i].IsValid() || Empty[i].GetDimensions() != EmptyDimensions[i])
			return __LINE__;
	}
	Rect.Invalidate();
	if (Rect != LRect())
		return __LINE__;

	// Edge and dimension setters
	Rect.SetLeft(-5);
	Rect.SetTop(-6);
	Rect.SetRight(15);
	Rect.SetBottom(24);
	if (Rect != LRect(-5, -6, 15, 24))
		return __LINE__;
	Rect.SetWidth(8);
	Rect.SetHeight(10);
	if (Rect != LRect(-5, -6, 3, 4))
		return __LINE__;
	Rect.SetWidth(0);
	Rect.SetHeight(-2);
	if (Rect != LRect(-5, -6, -5, -8) || Rect.IsValid())
		return __LINE__;

	// Union accumulates bounds from an invalid rectangle
	Rect.Invalidate();
	Rect.Union(Original);
	if (Rect != Original)
		return __LINE__;
	Rect.Union(LRect());
	Rect.Union(LRect(0, 0, 10, 10));
	Rect.Union(Rect);
	if (Rect != Original)
		return __LINE__;
	Rect.Union(LRect(-30, -5, 20, 70));
	if (Rect != LRect(-30, -20, 30, 70))
		return __LINE__;
	Rect.Union(LRect(80, 90, 100, 110));
	if (Rect != LRect(-30, -20, 100, 110))
		return __LINE__;

	// Intersection covers overlap, containment, touching and separation on each side
	const LRect Base(0, 0, 20, 30);
	const LRect Intersections[] = {
		LRect(10, 15, 40, 50), LRect(5, 6, 10, 12), LRect(-5, -6, 40, 50),
		Base, LRect(20, 0, 40, 30), LRect(-20, 0, 0, 30),
		LRect(0, 30, 20, 50), LRect(0, -20, 20, 0),
		LRect(40, 50, 60, 70), LRect(-40, -50, -20, -30),
	};
	const LRect Expected[] = {
		LRect(10, 15, 20, 30), LRect(5, 6, 10, 12), Base,
		Base, LRect(20, 0, 20, 30), LRect(0, 0, 0, 30),
		LRect(0, 30, 20, 30), LRect(0, 0, 20, 0),
		LRect(40, 50, 40, 50), LRect(0, 0, 0, 0),
	};
	for (int i = 0; i < 10; ++i)
	{
		Rect = Base;
		Rect.Intersect(Intersections[i]);
		if (Rect != Expected[i])
			return __LINE__;
		if (Base.Overlaps(Intersections[i]) != (i < 4) || Intersections[i].Overlaps(Base) != (i < 4))
			return __LINE__;
	}
	Rect = Base;
	Rect.Intersect(Rect);
	if (Rect != Base)
		return __LINE__;
	Rect.Intersect(LRect());
	if (Rect.IsValid())
		return __LINE__;
	Rect.Invalidate();
	Rect.Intersect(Base);
	if (Rect.IsValid() || Rect.Overlaps(Base) || Base.Overlaps(Rect))
		return __LINE__;

	// Points include the left/top edges and exclude the right/bottom edges
	const LVec2 Points[] = {
		LVec2(0, 0), LVec2(19, 29), LVec2(0, 15), LVec2(10, 0),
		LVec2(-1, 15), LVec2(10, -1), LVec2(20, 15), LVec2(10, 30), LVec2(20, 30),
	};
	for (int i = 0; i < 9; ++i)
	{
		if (Base.Overlaps(Points[i]) != (i < 4) || LRect().Overlaps(Points[i]))
			return __LINE__;
	}

	// Resize can grow, shrink and invert a rectangle
	Rect = Original;
	Rect.Resize(T(2));
	if (Rect != LRect(-12, -22, 32, 42))
		return __LINE__;
	Rect.Resize(T(-2));
	if (Rect != Original)
		return __LINE__;
	Rect.Resize(LVec2(3, -4));
	if (Rect != LRect(-13, -16, 33, 36))
		return __LINE__;
	if (Original.GetResized(3, -4) != Rect || Original.GetResized(LVec2(3, -4)) != Rect)
		return __LINE__;
	Rect = Base;
	Rect.Resize(T(-20));
	if (Rect.IsValid() || Rect != LRect(20, 20, 0, 10))
		return __LINE__;

	// Both translation overloads and their non-mutating counterparts
	Rect = Original;
	Rect.Translate(5, -7);
	if (Rect != LRect(-5, -27, 35, 33))
		return __LINE__;
	if (Original.GetTranslated(5, -7) != Rect || Original.GetTranslated(LVec2(5, -7)) != Rect)
		return __LINE__;
	Rect.Translate(LVec2(-5, 7));
	if (Rect != Original || Original != LRect(-10, -20, 30, 40))
		return __LINE__;

	// Edge translation clamps at the opposite edge and can expand again
	Rect = Base;
	Rect.TranslateTop(5);
	Rect.TranslateLeft(6);
	Rect.TranslateRight(7);
	Rect.TranslateBottom(8);
	if (Rect != LRect(6, 5, 27, 38))
		return __LINE__;
	Rect.TranslateTop(100);
	Rect.TranslateLeft(100);
	if (Rect != LRect(27, 38, 27, 38))
		return __LINE__;
	Rect.TranslateTop(-10);
	Rect.TranslateLeft(-11);
	Rect.TranslateRight(-100);
	Rect.TranslateBottom(-100);
	if (Rect != LRect(16, 28, 16, 28))
		return __LINE__;
	Rect.TranslateRight(3);
	Rect.TranslateBottom(4);
	if (Rect != LRect(16, 28, 19, 32))
		return __LINE__;

	// All horizontal and vertical modes combined, with and without offsets
	const LRect Layout(100, 200, 180, 300);
	const FRectHorizontalAlign Horizontal[] = {
		F_RECT_HALIGN_LEFT_OF, F_RECT_HALIGN_LEFT, F_RECT_HALIGN_CENTER,
		F_RECT_HALIGN_RIGHT, F_RECT_HALIGN_RIGHT_OF, F_RECT_HALIGN_NONE,
	};
	const FRectVerticalAlign Vertical[] = {
		F_RECT_VALIGN_ABOVE, F_RECT_VALIGN_TOP, F_RECT_VALIGN_CENTER,
		F_RECT_VALIGN_BOTTOM, F_RECT_VALIGN_BELOW, F_RECT_VALIGN_NONE,
	};
	const T Left[] = { 80, 100, 130, 160, 180, -10 };
	const T Top[] = { 170, 200, 235, 270, 300, -20 };
	for (int h = 0; h < 6; ++h)
	{
		for (int v = 0; v < 6; ++v)
		{
			Rect = LRect(-10, -20, 10, 10);
			Rect.Align(Layout, Horizontal[h], Vertical[v]);
			if (Rect != LRect(Left[h], Top[v], Left[h] + 20, Top[v] + 30))
				return __LINE__;
			Rect = LRect(-10, -20, 10, 10);
			Rect.Align(Layout, Horizontal[h], Vertical[v], 3, -4);
			if (Rect != LRect(Left[h] + 3, Top[v] - 4, Left[h] + 23, Top[v] + 26))
				return __LINE__;
		}
	}
	Rect = LRect(0, 0, 100, 120);
	Rect.Align(Layout, F_RECT_HALIGN_CENTER, F_RECT_VALIGN_CENTER);
	if (Rect != LRect(90, 190, 190, 310))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FRect
// Description:	Test all public rectangle types and full-range integer validity
// ----------------------------------------------------------------
static int FUnitTest_FRect()
{
	int Result = TestFRect<int16>();
	if (Result != 0)
		return Result;
	Result = TestFRect<int32>();
	if (Result != 0)
		return Result;
	Result = TestFRect<float32>();
	if (Result != 0)
		return Result;

	const int32 Min = FNumericLimits<int32>::GetMin();
	const int32 Max = FNumericLimits<int32>::GetMax();
	if (!FRectInt32(Min, Min, Max, Max).IsValid() ||
		!FRectInt32(Min, 0, Max, 1).IsValid() || !FRectInt32(0, Min, 1, Max).IsValid())
		return __LINE__;

	// Clamp promoted sums before narrowing back to int16
	FRectInt16 Narrow(30000, 30000, 31000, 31000);
	Narrow.TranslateTop(10000);
	Narrow.TranslateLeft(10000);
	if (Narrow != FRectInt16(31000, 31000, 31000, 31000))
		return __LINE__;
	Narrow = FRectInt16(-31000, -31000, -30000, -30000);
	Narrow.TranslateRight(-10000);
	Narrow.TranslateBottom(-10000);
	if (Narrow != FRectInt16(-31000, -31000, -31000, -31000))
		return __LINE__;

	FRectInt32 CenteredInteger(0, 0, 2, 4);
	CenteredInteger.Align(FRectInt32(0, 0, 5, 7), F_RECT_HALIGN_CENTER, F_RECT_VALIGN_CENTER);
	if (CenteredInteger != FRectInt32(1, 1, 3, 5))
		return __LINE__;

	// Fractional coordinates retain precision in construction, resize and translation
	const FRectfloat32 Fractional = FRectfloat32::SizeConstruct(FVector2<float32>(-1.5f, 2.25f), FVector2<float32>(3.25f, 4.5f));
	if (Fractional != FRectfloat32(-1.5f, 2.25f, 1.75f, 6.75f) || Fractional.GetDimensions() != FVector2<float32>(3.25f, 4.5f))
		return __LINE__;
	if (Fractional.GetResized(0.25f, -0.5f) != FRectfloat32(-1.75f, 2.75f, 2.0f, 6.25f) ||
		Fractional.GetTranslated(0.5f, -0.25f) != FRectfloat32(-1.0f, 2.0f, 2.25f, 6.5f))
		return __LINE__;
	FRectfloat32 Centered(0, 0, 2, 4);
	Centered.Align(FRectfloat32(0, 0, 5, 7), F_RECT_HALIGN_CENTER, F_RECT_VALIGN_CENTER);
	if (Centered != FRectfloat32(1.5f, 1.5f, 3.5f, 5.5f))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FRect", nullptr, FUnitTest_FRect);
