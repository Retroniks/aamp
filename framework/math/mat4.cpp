// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "mat4.h"

void mat4::LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up)
{
	vec3 Right = View.Cross(Up);
	vec3 RealUp = Right.Cross(View);

	LoadIdentity();
	SetRight(Right);
	SetUp(RealUp);
	SetView(-View);
	Translate(-Position);
}
