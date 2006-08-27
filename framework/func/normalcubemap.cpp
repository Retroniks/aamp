// ----------------------------------------------------------------
// File: normalcubemap.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/math.h>
#include "normalcubemap.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
void CNormalCubeMap::Create(uint32 Size)
{
	uint8 *pData = new uint8 [Size * Size * 3];
	uint8 *pCurrentByte;

	NMath::TVector3<fp64> Vector;

	fp64 HalfSize = Size / 2.0;

	// Create texture
	CTexture::SetTarget(CTexture::TARGET_TEXTURE_CUBE_MAP);
	CTexture::Create();
	CTexture::Bind();
	CTexture::SetWrap(CTexture::WRAP_CLAMP_TO_EDGE);

	// Positive X
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = HalfSize;
			Vector.y = -(i - HalfSize + 0.5);
			Vector.z = -(j - HalfSize + 0.5);
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_POS_X, pData, Size, Size, CTexture::FORMAT_RGB8);

	// Negative X
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = -HalfSize;
			Vector.y = -(i - HalfSize + 0.5);
			Vector.z = j - HalfSize + 0.5;
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_NEG_X,pData,Size,Size,CTexture::FORMAT_RGB8);

	// Positive Y
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = j - HalfSize + 0.5;
			Vector.y = HalfSize;
			Vector.z = i - HalfSize + 0.5;
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_POS_Y,pData,Size,Size,CTexture::FORMAT_RGB8);

	// Negative Y
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = j - HalfSize + 0.5;
			Vector.y = -HalfSize;
			Vector.z = -(i - HalfSize + 0.5);
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_NEG_Y,pData,Size,Size,CTexture::FORMAT_RGB8);

	// Positive Z
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = j - HalfSize + 0.5;
			Vector.y = -(i - HalfSize + 0.5);
			Vector.z = HalfSize;
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_POS_Z,pData,Size,Size,CTexture::FORMAT_RGB8);

	// Negative Z
	pCurrentByte = pData;

	for (int i = 0; i < Size; i++)
		for (int j = 0; j < Size; j++)
		{
			Vector.x = -(j - HalfSize + 0.5);
			Vector.y = -(i - HalfSize + 0.5);
			Vector.z = -HalfSize;
			Vector.Normalize();

			// [-1,1] -> [0,1]
			Vector /= 2.0;
			Vector.x += 0.5;
			Vector.y += 0.5;
			Vector.z += 0.5;

			pCurrentByte[0] = int(Vector.x * 255);
			pCurrentByte[1] = int(Vector.y * 255);
			pCurrentByte[2] = int(Vector.z * 255);
			pCurrentByte += 3;
		}

	CTexture::SendImage2D(CTexture::FACE_CUBE_MAP_NEG_Z,pData,Size,Size,CTexture::FORMAT_RGB8);

	SafeArrayDelete(pData);
}
