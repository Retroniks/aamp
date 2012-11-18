// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: vectormath.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "vectormath.h"
#include "math.h"
#include "mat4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
mat4 FVectorMath::LookAt(const vec3& View, const vec3& Up)
{
	vec3 z = View;
	vec3 x = Cross(z, Up); x.Normalize();
	vec3 y = Cross(x, z);

	mat4 M;
	M.LoadIdentity();
	M.SetRow(0, x);
	M.SetRow(1, y);
	M.SetRow(2, -z);
	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
mat4 FVectorMath::LookAt(const vec3& Position, const vec3& View, const vec3& Up)
{
	mat4 M = LookAt(View, Up);
	M.Translate(-Position);
	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProjectionOrtho
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
mat4 FVectorMath::ProjectionOrtho(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax)
{
	fp32 invxdelta = 1.0f / (xmax - xmin);
	fp32 invydelta = 1.0f / (ymax - ymin);
	fp32 invzdelta = 1.0f / (zmax - zmin);

	mat4 M;
	FMemZero(&M, sizeof(M));

	M[0][0] = 2*invxdelta;
	M[1][1] = 2*invydelta;
	M[2][2] = -2*invzdelta;
	M[3][3] = 1.0f;
	M[3][0] = -(xmax + xmin) * invxdelta;
	M[3][1] = -(ymax + ymin) * invydelta;
	M[3][2] = -(zmax + zmin) * invzdelta;

	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProjectionPerspective
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
mat4 FVectorMath::ProjectionPerspective(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	fp32 f = 1.0f / FMath::Tan(Fov * 0.5f);
	fp32 d = 1.0f / (Near - Far);

	mat4 M;
	FMemZero(&M, sizeof(M));

	M[0][0] = f / Aspect;
	M[1][1] = f;
	M[2][2] = (Far + Near) * d;
	M[3][2] = (2.0f * Far * Near) * d;
	M[2][3] = -1;

	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCameraVectors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FVectorMath::GetCameraVectors(const FMatrix4& ViewMat, vec3& rFwd, vec3& rRight, vec3& rUp)
{
	rUp = ViewMat.GetRow(1);
	rFwd = -ViewMat.GetRow(2);
	rRight = ViewMat.GetRow(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ComputeArealCoordinates
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FVectorMath::ComputeArealCoordinates(const vec2& p0, const vec2& p1, const vec2& p2, const vec2& p, fp32& w0, fp32& w1, fp32& w2, fp32 eps)
{
	vec2 e10 = p1 - p0;
	vec2 e20 = p2 - p0;

	fp32 i = (e10.y * e20.x - e10.x * e20.y);
	fp32 j = (e20.y * e10.x - e20.x * e10.y);

	if (i == 0 || j == 0)
		return false;

	vec2 v = p - p0;

	w1 = (v.y * e20.x - v.x * e20.y) / i;
	w2 = (v.y * e10.x - v.x * e10.y) / j;
	w0 = 1.0f - w1 - w2;

	if (w0 < eps || w1 < eps || w2 < eps)
		return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ComputeSphericalCoordinate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FVectorMath::ComputeCartesianFromSphericalCoordinate(fp32 Radius, fp32 Phi, fp32 Theta)
{
	fp32 SinPhi = FMath::Sin(Phi);

	return vec3(Radius * FMath::Cos(Theta) * SinPhi, Radius * FMath::Cos(Phi), Radius * FMath::Sin(Theta) * SinPhi);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClosestPointOnLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec2 FVectorMath::ComputeClosestPointOnLine(const vec2& Point, const vec2& LineStartPoint, const vec2& LineEndPoint)
{
	vec2 LineDirection = LineEndPoint - LineStartPoint;
	vec2 Vector1 = Point - LineStartPoint;

	fp32 LineLength = LineDirection.GetLength();

	LineDirection.Normalize();

	fp32 t = Dot(LineDirection, Vector1);

	if (t <= 0)
		return LineStartPoint;

	if (t >= LineLength)
		return LineEndPoint;

	return LineStartPoint + LineDirection * t;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClosestPointOnLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FVectorMath::ComputeClosestPointOnLine(const vec3& Point, const vec3& LineStartPoint, const vec3& LineEndPoint)
{
	vec3 LineDirection	= LineEndPoint - LineStartPoint;
	vec3 Vector1		= Point - LineStartPoint;

	fp32 LineLength = LineDirection.GetLength();

	LineDirection.Normalize();

	fp32 t = Dot(LineDirection, Vector1);

	if (t <= 0)
		return LineStartPoint;

	if (t >= LineLength)
		return LineEndPoint;

	return LineStartPoint + LineDirection * t;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClosestPointOnPlane
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FVectorMath::ComputeClosestPointOnPlane(const vec3& Point, const vec3& PlaneOrigin, const vec3& PlaneNormal)
{
	vec3 v = Point - PlaneOrigin;

	return PlaneOrigin + v - ProjectVector(v, PlaneNormal);
}

// Old stuff saved for reference
#ifdef FOOBAR

/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RandomSphereCoords
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 RandomSphereCoords(fp32 Radius)
{
	fp32 Phi	= PI * NFoo::Randomfp3232();
	fp32 Theta	= 2.0f * PI * NFoo::Randomfp3232();
	fp32 SinPhi = NFoo::sin(Phi);
	Radius		= (Radius - 0.01f) * NFoo::Randomfp3232() + 0.01f;

	return vec3(Radius * NFoo::cos(Theta) * SinPhi, Radius * NFoo::sin(Theta) * SinPhi, Radius * NFoo::cos(Phi));
}
*/
/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PointOnLine
// Description: Check if a point lies on a line
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool PointOnLine(const vec3 &_Point, const vec3 &_LineStartPoint, const vec3 &_LineEndPoint)
{
	if (_Point == _LineStartPoint || _Point == _LineEndPoint)
		return true;

    vec3 LineVector	= _LineEndPoint - _LineStartPoint;
	vec3 u			= _Point - _LineStartPoint;
	vec3 v			= _Point - _LineEndPoint;

	LineVector.Normalize();
	u.Normalize();
	v.Normalize();

	if (u.Dot(LineVector) < 1.0f - EPSILON)
		return false;

	if (v.Dot(-LineVector) < 1.0f - EPSILON)
		return false;

	return true;
}
*/

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInsideTriangle
// Description: Check if a point lies inside a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool IsPointInsideTriangle(const vec2& p, const vec2& v0, const vec2& v1, const vec2& v2, fp32 Epsilon)
{
	vec2 n, v;

	//
	v = p - v0;
	n = vec2(-(v1 - v0).y, (v1 - v0).x);

	if (Dot(v, n) < Epsilon)
		return false;

	//
	v = p - v1;
	n = vec2(-(v2 - v1).y, (v2 - v1).x);

	if (Dot(v, n) < Epsilon)
		return false;

	//
	v = p - v2;
	n = vec2(-(v0 - v2).y, (v0 - v2).x);

	if (Dot(v, n) < Epsilon)
		return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PointInsideTriangle
// Description: Check if a point lies inside a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool IsPointInsideTriangle(const vec3& p, const vec3& v0, const vec3& v1, const vec3& v2, const vec3& n, fp32 Epsilon)
{
	vec3 v, EdgeNormal;

	v = p - v0;
	EdgeNormal = Cross(n, v1 - v0);

	if (Dot(v, EdgeNormal) < Epsilon)
		return false;

	v = p - v1;
	EdgeNormal = Cross(n, v2 - v1);

	if (Dot(v, EdgeNormal) < Epsilon)
		return false;

	v = p - v2;
	EdgeNormal = Cross(n, v0 - v2);

	if (Dot(v, EdgeNormal) < Epsilon)
		return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LineSegmentIntersectionTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LineSegmentIntersectionTest(const vec2& s0, const vec2& e0, const vec2& s1, const vec2& e1)
{
	fp32 u,n = (e1.y - s1.y)*(e0.x - s0.x) - (e1.x - s1.x)*(e0.y - s0.y);

	if (FMath::Abs(n) < 0.00001f)
		return false;

	u = ((e1.x - s1.x)*(s0.y - s1.y) - (e1.y - s1.y)*(s0.x - s1.x)) / n;

	if (u >= 0 && u <= 1)
		return true;

	u = ((e0.x - s0.x)*(s0.y - s1.y) - (e0.y - s0.y)*(s0.x - s1.x)) / n;

	if (u >= 0 && u <= 1)
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PointInsidePolygon
// Description: Check if a point lies inside a polygon
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool PointInsidePolygon(const vec3& _Point, int32 _NumVertices, const vec3 _aVertices[], const vec3& _Normal)
{
	if (_NumVertices < 3)
		return false;

	vec3 V1,  V2,  LineDir;

	for (int32 i = 0; i < _NumVertices; i++)
	{
		LineDir		= _aVertices[(i + 1) % _NumVertices] - _aVertices[i];
		V1			= _Point - _aVertices[i];
		V2			= _Point - _aVertices[(i + 1) % _NumVertices];

		if (LineDir.Dot(V1) * LineDir.Dot(V2) > 0)
			continue;

		if (V1.Dot(CrossProduct(_Normal, LineDir)) < 0)
			return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PointBoxIntersectionTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool PointBoxIntersectionTest(const vec3& _Point, const vec3& _BoxCenter, fp32 _BoxWidth, fp32 _BoxHeight, fp32 _BoxDepth)
{
	if (_Point.x > _BoxCenter.x - _BoxWidth  && _Point.x < _BoxCenter.x + _BoxWidth &&
	        _Point.y > _BoxCenter.y - _BoxHeight && _Point.y < _BoxCenter.y + _BoxHeight &&
	        _Point.z > _BoxCenter.z - _BoxDepth  && _Point.z < _BoxCenter.z + _BoxDepth)
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LinePlaneIntersectionTest
// Description: Check if a line intersects a plane
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LinePlaneIntersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _PlaneOrigin, const vec3& _PlaneNormal, vec3& _rIntersectionPoint)
{
	fp32 OriginDistance = -_PlaneOrigin.Dot(_PlaneNormal);

	if ((_PlaneNormal.Dot(_LineStartPoint) + OriginDistance) * (_PlaneNormal.Dot(_LineEndPoint) + OriginDistance) >= 0)
		return false;

	vec3 Direction		= (_LineEndPoint - _LineStartPoint).Normalize();
	fp32 Numerator		= -_PlaneNormal.Dot(_LineStartPoint) - OriginDistance;
	fp32 Denominator	=  _PlaneNormal.Dot(Direction);

	Denominator == 0.0f ? _rIntersectionPoint = _LineStartPoint : _rIntersectionPoint = _LineStartPoint + Direction * (Numerator / Denominator);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LinePlaneIntersectionTest
// Description: Check if a line intersects a plane
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LinePlaneIntersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _PlaneOrigin, const vec3& _PlaneNormal, vec3& _rIntersectionPoint, fp32& _rWeight)
{
	fp32 OriginDistance = -_PlaneOrigin.Dot(_PlaneNormal);

	if ((_PlaneNormal.Dot(_LineStartPoint) + OriginDistance) * (_PlaneNormal.Dot(_LineEndPoint) + OriginDistance) >= 0)
		return false;

	vec3 Direction		= _LineEndPoint - _LineStartPoint;
	fp32 InvLength		=  1.0f / Direction.GetLength();
	Direction			*= InvLength;
	fp32 Numerator		= -_PlaneNormal.Dot(_LineStartPoint) - OriginDistance;
	fp32 Denominator	=  _PlaneNormal.Dot(Direction);

	if (Denominator == 0.0f)
	{
		_rWeight = 0;
		_rIntersectionPoint = _LineStartPoint;
	}
	else
	{
		fp32 Dist = Numerator / Denominator;

		_rWeight = Dist * InvLength;
		_rIntersectionPoint = _LineStartPoint + Direction * Dist;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LineTriIntersectionTest
// Description: Check if a line intersects a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LineTriIntersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2, const vec3& _Normal)
{
	fp32 OriginDistance = -_Normal.Dot(_Vertex0);

	if ((_Normal.Dot(_LineStartPoint) + OriginDistance) * (_Normal.Dot(_LineEndPoint) + OriginDistance) >= 0)
		return false;

	vec3 Point,  LineDirection = (_LineEndPoint - _LineStartPoint).Normalize();
	fp32 Numerator   = -_Normal.Dot(_LineStartPoint) - OriginDistance;
	fp32 Denominator =  _Normal.Dot(LineDirection);

	Denominator == 0.0f ? Point = _LineStartPoint : Point = _LineStartPoint + LineDirection * (Numerator / Denominator);

	if (IsPointInsideTriangle(Point, _Vertex0, _Vertex1, _Vertex2, _Normal))
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LineTriIntersectionTest
// Description: Check if a line intersects a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LineTriIntersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _LightDirection, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2, const vec3& _Normal)
{
	fp32 OriginDistance = -_Normal.Dot(_Vertex0);

	if ((_Normal.Dot(_LineStartPoint) + OriginDistance) * (_Normal.Dot(_LineEndPoint) + OriginDistance) >= 0)
		return false;

	vec3 Point;
	fp32 Numerator   = -_Normal.Dot(_LineStartPoint) - OriginDistance;
	fp32 Denominator =  _Normal.Dot(_LightDirection);

	Denominator == 0.0f ? Point = _LineStartPoint : Point = _LineStartPoint + _LightDirection * (Numerator / Denominator);

	if (IsPointInsideTriangle(Point, _Vertex0, _Vertex1, _Vertex2, _Normal))
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LineTriIntersectionTest
// Description: Check if a line intersects a triangle and
//				returns the intersection point
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LineTriIntersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2, const vec3& _Normal, vec3& _rIntersectionPoint)
{
	fp32 OriginDistance = -_Normal.Dot(_Vertex0);

	if ((_Normal.Dot(_LineStartPoint) + OriginDistance) * (_Normal.Dot(_LineEndPoint) + OriginDistance) >= 0)
		return false;

	vec3 LineDirection = (_LineEndPoint - _LineStartPoint).Normalize();
	fp32 Numerator   = -_Normal.Dot(_LineStartPoint) - OriginDistance;
	fp32 Denominator =  _Normal.Dot(LineDirection);

	Denominator == 0.0f ? _rIntersectionPoint = _LineStartPoint : _rIntersectionPoint = _LineStartPoint + LineDirection * (Numerator / Denominator);

	if (IsPointInsideTriangle(_rIntersectionPoint, _Vertex0, _Vertex1, _Vertex2, _Normal))
		return true;

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LineCubeInsersectionTest
// Description: Check if a line intersects a cube
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool LineCubeInsersectionTest(const vec3& _LineStartPoint, const vec3& _LineEndPoint, const vec3& _CubeCenter, fp32 _CubeSize)
{
	if (_LineStartPoint.x < _CubeCenter.x + _CubeSize && _LineStartPoint.x > _CubeCenter.x - _CubeSize &&
	        _LineStartPoint.y < _CubeCenter.y + _CubeSize && _LineStartPoint.y > _CubeCenter.y - _CubeSize &&
	        _LineStartPoint.z < _CubeCenter.z + _CubeSize && _LineStartPoint.z > _CubeCenter.z - _CubeSize)
		return true;

	if (_LineEndPoint.x < _CubeCenter.x + _CubeSize && _LineEndPoint.x > _CubeCenter.x - _CubeSize &&
	        _LineEndPoint.y < _CubeCenter.y + _CubeSize && _LineEndPoint.y > _CubeCenter.y - _CubeSize &&
	        _LineEndPoint.z < _CubeCenter.z + _CubeSize && _LineEndPoint.z > _CubeCenter.z - _CubeSize)
		return true;

	vec3 Point;

	// X
	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter + vec3(_CubeSize, 0, 0), vec3(1, 0, 0), Point))
	{
		if (Point.y <= _CubeCenter.y + _CubeSize && Point.y >= _CubeCenter.y - _CubeSize &&
		        Point.z <= _CubeCenter.z + _CubeSize && Point.z >= _CubeCenter.z - _CubeSize)
			return true;
	}

	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter - vec3(_CubeSize, 0, 0), vec3(-1, 0, 0), Point))
	{
		if (Point.y <= _CubeCenter.y + _CubeSize && Point.y >= _CubeCenter.y - _CubeSize &&
		        Point.z <= _CubeCenter.z + _CubeSize && Point.z >= _CubeCenter.z - _CubeSize)
			return true;
	}

	// Y
	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter + vec3(0, _CubeSize, 0), vec3(0, 1, 0), Point))
	{
		if (Point.x <= _CubeCenter.x + _CubeSize && Point.x >= _CubeCenter.x - _CubeSize &&
		        Point.z <= _CubeCenter.z + _CubeSize && Point.z >= _CubeCenter.z - _CubeSize)
			return true;
	}

	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter - vec3(0, _CubeSize, 0), vec3(0, -1, 0), Point))
	{
		if (Point.x <= _CubeCenter.x + _CubeSize && Point.x >= _CubeCenter.x - _CubeSize &&
		        Point.z <= _CubeCenter.z + _CubeSize && Point.z >= _CubeCenter.z - _CubeSize)
			return true;
	}

	// Z
	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter + vec3(0, 0, _CubeSize), vec3(0, 0, 1), Point))
	{
		if (Point.x <= _CubeCenter.x + _CubeSize && Point.x >= _CubeCenter.x - _CubeSize &&
		        Point.y <= _CubeCenter.y + _CubeSize && Point.y >= _CubeCenter.y - _CubeSize)
			return true;
	}

	if (LinePlaneIntersectionTest(_LineStartPoint, _LineEndPoint, _CubeCenter - vec3(0, 0, _CubeSize), vec3(0, 0, -1), Point))
	{
		if (Point.x <= _CubeCenter.x + _CubeSize && Point.x >= _CubeCenter.x - _CubeSize &&
		        Point.y <= _CubeCenter.y + _CubeSize && Point.y >= _CubeCenter.y - _CubeSize)
			return true;
	}

	return false;
}

/*
public bool Intersects(Ray ray,  fp32 maxT)
{
    fp32 t;

    if (((t = (Maxs.X - ray.O.X)/ray.D.X)>0 && t<=maxT) ||
        ((t = (Mins.X - ray.O.X)/ray.D.X)>0 && t<=maxT))
    {
        Vector3 point = ray.Calculate(t);
        if (point.Y < Maxs.Y && point.Y > Mins.Y &&
            point.Z < Maxs.Z && point.Z > Mins.Z)
            return true;
    }

    if (((t = (Maxs.Y - ray.O.Y)/ray.D.Y)>0 && t<=maxT) ||
        ((t = (Mins.Y - ray.O.Y)/ray.D.Y)>0 && t<=maxT))
    {
        Vector3 point = ray.Calculate(t);
        if (point.X < Maxs.X && point.X > Mins.X &&
            point.Z < Maxs.Z && point.Z > Mins.Z)
            return true;
    }

    if (((t = (Maxs.Z - ray.O.Z)/ray.D.Z)>0 && t<=maxT) ||
        ((t = (Mins.Z - ray.O.Z)/ray.D.Z)>0 && t<=maxT))
    {
        Vector3 point = ray.Calculate(t);
        if (point.X < Maxs.X && point.X > Mins.X &&
            point.Y < Maxs.Y && point.Y > Mins.Y)
            return true;
    }

    return false;
}
*/

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SphereTriEdgesIntersectionTest
// Description: Check if a sphere collides with triangle edge
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool SphereTriEdgesIntersectionTest(const vec3& _SphereCenter, fp32 _SphereRadius, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2, vec3& _IntersectionNormal, fp32& _Distance)
{
	vec3 IntersectionNormals[3];
	fp32 Distances[3];

	IntersectionNormals[0] = _SphereCenter - ClosestPointOnLine(_SphereCenter, _Vertex0, _Vertex1); Distances[0] = IntersectionNormals[0].GetLength();
	IntersectionNormals[1] = _SphereCenter - ClosestPointOnLine(_SphereCenter, _Vertex1, _Vertex2); Distances[1] = IntersectionNormals[1].GetLength();
	IntersectionNormals[2] = _SphereCenter - ClosestPointOnLine(_SphereCenter, _Vertex2, _Vertex0); Distances[2] = IntersectionNormals[2].GetLength();

	if (Distances[0] < _SphereRadius || Distances[1] < _SphereRadius || Distances[2] < _SphereRadius)
	{
		if (Distances[0] <= Distances[1] && Distances[0] <= Distances[2])
		{
			_Distance = Distances[0];
			_IntersectionNormal = IntersectionNormals[0];
			_IntersectionNormal.Normalize();

			return true;
		}
		else if (Distances[1] <= Distances[0] && Distances[1] <= Distances[2])
		{
			_Distance = Distances[1];
			_IntersectionNormal = IntersectionNormals[1];
			_IntersectionNormal.Normalize();

			return true;
		}
		else if (Distances[2] <= Distances[0] && Distances[2] <= Distances[1])
		{
			_Distance = Distances[2];
			_IntersectionNormal = IntersectionNormals[2];
			_IntersectionNormal.Normalize();

			return true;
		}
	}

	/*
	// Edge 2
	IntersectionNormal = _SphereCenter - ClosestPointOnLine(_Vertex1, _Vertex2, _SphereCenter);

	if ((Distance = IntersectionNormal.GetLength()) < _SphereRadius)
	{
		_Distance = Distance;
		_IntersectionNormal = IntersectionNormal;
		_IntersectionNormal.Normalize();

		return true;
	}

	// Edge 3
	IntersectionNormal = _SphereCenter - ClosestPointOnLine(_Vertex2, _Vertex0, _SphereCenter);

	if ((Distance = IntersectionNormal.GetLength()) < _SphereRadius)
	{
		_Distance = Distance;
		_IntersectionNormal = IntersectionNormal;
		_IntersectionNormal.Normalize();

		return true;
	}*/

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SphereTriIntersectionTest
// Description: Check if a sphere collides with a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool SphereTriIntersectionTest(const vec3& _SphereCenter, fp32 _SphereRadius, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2, const vec3& _Normal, vec3& _IntersectionNormal, fp32& _Distance)
{
	fp32 Distance = _Normal.Dot(_SphereCenter) - _Normal.Dot(_Vertex0);

	if (FMath::Abs(Distance) >= _SphereRadius)
	{
		// No collision
		return false;
	}
	else
	{
		//if (PointInsideTriangle(_SphereCenter - _FaceNormal * Distance, _aFaceVertices))//, _FaceNormal))
		if (IsPointInsideTriangle(_SphereCenter, _Vertex0, _Vertex1, _Vertex2, _Normal))
		{
			// Collides with the plane
			_IntersectionNormal = _Normal;
			_Distance = Distance;

			return true;
		}
		else if (SphereTriEdgesIntersectionTest(_SphereCenter, _SphereRadius, _Vertex0, _Vertex1, _Vertex2, _IntersectionNormal, _Distance))
		{
			// Collides with an edge
			return true;
		}

		// No collision
		return false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SphereBoxIntersectionTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool SphereBoxIntersectionTest(const vec3& _SphereCenter, fp32 _SphereRadius, const vec3& _BoxCenter, fp32 _BoxWidth, fp32 _BoxHeight, fp32 _BoxDepth)
{
	fp32 Distance = 0.0f;
	fp32 d;

	// X
	d = _BoxCenter.x + _BoxWidth;

	if (_SphereCenter.x > d)
	{
		d = _SphereCenter.x - d;
		Distance += d * d;
	}
	else
	{
		d = _BoxCenter.x - _BoxWidth;

		if (_SphereCenter.x < d)
		{
			d -= _SphereCenter.x;
			Distance += d * d;
		}
	}

	// Y
	d = _BoxCenter.y + _BoxHeight;

	if (_SphereCenter.y > d)
	{
		d = _SphereCenter.y - d;
		Distance += d * d;
	}
	else
	{
		d = _BoxCenter.y - _BoxHeight;

		if (_SphereCenter.y < d)
		{
			d -= _SphereCenter.y;
			Distance += d * d;
		}
	}

	// Z
	d = _BoxCenter.z + _BoxDepth;

	if (_SphereCenter.z > d)
	{
		d = _SphereCenter.z - d;
		Distance += d * d;
	}
	else
	{
		d = _BoxCenter.z - _BoxDepth;

		if (_SphereCenter.z < d)
		{
			d -= _SphereCenter.z;
			Distance += d * d;
		}
	}

	return Distance < _SphereRadius * _SphereRadius;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SphereCubeIntersectionTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool SphereCubeIntersectionTest(const vec3& _SphereCenter, fp32 _SphereRadius, const vec3& _CubeCenter, fp32 _CubeSize)
{
	return SphereBoxIntersectionTest(_SphereCenter, _SphereRadius, _CubeCenter, _CubeSize, _CubeSize, _CubeSize);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SphereSphereIntersectionTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool SphereSphereIntersectionTest(const vec3& _Sphere1Center, fp32 _Sphere1Radius, const vec3& _Sphere2Center, fp32 _Sphere2Radius)
{
	if ((_Sphere1Center - _Sphere2Center).GetLength() < _Sphere1Radius + _Sphere2Radius)
		return true;
	else
		return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BoxFaceIntersectionTest
// Description: Check if a box collides with a triangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool BoxFaceIntersectionTest(const vec3& _BoxCenter, fp32 _BoxXSize, fp32 _BoxYSize, fp32 _BoxZSize, const vec3& _Vertex0, const vec3& _Vertex1, const vec3& _Vertex2)
{
	//======================== X-tests ========================
#define AXISTEST_X01(a,  e10,  fa,  fb)							    \
		p0 = a*v0.y - e10*v0.z;										\
		p2 = a*v2.y - e10*v2.z;										\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * _BoxYSize + fb * _BoxZSize;						\
		if (Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_X2(a,  e10,  fa,  fb)								\
		p0 = a*v0.y - e10*v0.z;										\
		p1 = a*v1.y - e10*v1.z;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * _BoxYSize + fb * _BoxZSize;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	//======================== Y-tests ========================
#define AXISTEST_Y02(a,  e10,  fa,  fb)								\
		p0 = -a*v0.x + e10*v0.z;										\
		p2 = -a*v2.x + e10*v2.z;										\
		if (p0 < p2) { Min_=p0; Max_=p2; } else { Min_=p2; Max_=p0; }	\
		rad = fa * _BoxXSize + fb * _BoxZSize;						\
		if ( Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_Y1(a,  e10,  fa,  fb)								\
		p0 = -a*v0.x + e10*v0.z;										\
		p1 = -a*v1.x + e10*v1.z;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * _BoxXSize + fb * _BoxZSize;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	//======================== Z-tests ========================
#define AXISTEST_Z12(a,  e10,  fa,  fb)								\
		p1 = a*v1.x - e10*v1.y;										\
		p2 = a*v2.x - e10*v2.y;										\
		if (p2 < p1) { Min_=p2; Max_=p1; } else { Min_=p1; Max_=p2; }	\
		rad = fa * _BoxXSize + fb * _BoxYSize;						\
		if (Min_ > rad || Max_ < -rad) return 0;

#define AXISTEST_Z0(a,  e10,  fa,  fb)								\
		p0 = a*v0.x - e10*v0.y;										\
		p1 = a*v1.x - e10*v1.y;										\
		if (p0 < p1) { Min_=p0; Max_=p1; } else { Min_=p1; Max_=p0; }	\
		rad = fa * _BoxXSize + fb * _BoxYSize;						\
		if (Min_ > rad || Max_ < -rad) return 0;

	vec3 v0, v1, v2;
	vec3 e0, e1, e2;

	fp32 Min_, Max_, p0, p1, p2, rad, fex, fey, fez;

	v0 = _Vertex0 - _BoxCenter;
	v1 = _Vertex1 - _BoxCenter;
	v2 = _Vertex2 - _BoxCenter;

	e0 = v1 - v0;
	e1 = v2 - v1;
	e2 = v0 - v2;

	fex = FMath::Abs(e0.x);
	fey = FMath::Abs(e0.y);
	fez = FMath::Abs(e0.z);
	AXISTEST_X01(e0.z,  e0.y,  fez,  fey);
	AXISTEST_Y02(e0.z,  e0.x,  fez,  fex);
	AXISTEST_Z12(e0.y,  e0.x,  fey,  fex);

	fex = FMath::Abs(e1.x);
	fey = FMath::Abs(e1.y);
	fez = FMath::Abs(e1.z);
	AXISTEST_X01(e1.z,  e1.y,  fez,  fey);
	AXISTEST_Y02(e1.z,  e1.x,  fez,  fex);
	AXISTEST_Z0(e1.y,  e1.x,  fey,  fex);

	fex = FMath::Abs(e2.x);
	fey = FMath::Abs(e2.y);
	fez = FMath::Abs(e2.z);
	AXISTEST_X2(e2.z,  e2.y,  fez,  fey);
	AXISTEST_Y1(e2.z,  e2.x,  fez,  fex);
	AXISTEST_Z12(e2.y,  e2.x,  fey,  fex);

	// 1.

	// Test in X-direction
	Min_ = FMin(v0.x, FMin(v1.x, v2.x));
	Max_ = FMax(v0.x, FMax(v1.x, v2.x));

	if (Min_ > _BoxXSize || Max_ < -_BoxXSize)
		return false;

	// Test in Y-direction
	Min_ = FMin(v0.y, FMin(v1.y, v2.y));
	Max_ = FMax(v0.y, FMax(v1.y, v2.y));

	if (Min_ > _BoxYSize || Max_ < -_BoxYSize)
		return false;

	// Test in Z-direction
	Min_ = FMin(v0.z, FMin(v1.z, v2.z));
	Max_ = FMax(v0.z, FMax(v1.z, v2.z));

	if (Min_ > _BoxZSize || Max_ < -_BoxZSize)
		return false;

	// 2. Plane Intersection?
	vec3 Normal = CrossProduct(e0, e1);
	fp32 D = -Normal.Dot(v0);  // Plane eq: normal.x + d = 0

	vec3 VMin, VMax;

	if (Normal.x > 0.0f)
	{
		VMin.x = -_BoxXSize;
		VMax.x =  _BoxXSize;
	}
	else
	{
		VMin.x =  _BoxXSize;
		VMax.x = -_BoxXSize;
	}

	if (Normal.y > 0.0f)
	{
		VMin.y = -_BoxYSize;
		VMax.y =  _BoxYSize;
	}
	else
	{
		VMin.y =  _BoxYSize;
		VMax.y = -_BoxYSize;
	}

	if (Normal.z > 0.0f)
	{
		VMin.z = -_BoxZSize;
		VMax.z =  _BoxZSize;
	}
	else
	{
		VMin.z =  _BoxZSize;
		VMax.z = -_BoxZSize;
	}

	if (Normal.Dot(VMin) + D > 0.0f)
		return false;

	if (Normal.Dot(VMax) + D >= 0.0f)
		return true;

	return false;
}
#endif
