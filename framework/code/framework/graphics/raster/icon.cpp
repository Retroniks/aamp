// ----------------------------------------------------------------
// File: icon.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/io/virtualfilesystem.h>
#include "icon.h"

constexpr uint32 ICO_FORMAT_HASH = FHash32("ico");
constexpr uint8 ICO_PNG_SIGNATURE[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FIcon::Read(const FString& Filename)
{
	FUniquePtr<FReader> pReader = FVirtualFileSystem::OpenRead(Filename);
	if (pReader == nullptr)
		return false;

	return Read(*pReader);
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	N/A
// ----------------------------------------------------------------
bool FIcon::Read(FReader& rReader)
{
	F_ASSERT(rReader.IsReady());

	if (rReader.GetFormatHash() == ICO_FORMAT_HASH)
	{
		const fint Size = rReader.GetSize() - rReader.GetPosition();

		FMemoryWriter Data;
		if (rReader.ReadTo(Data, Size) != Size)
			return false;

		// Read ICO directory
		FMemoryReader Directory(Data);
		uint16 Reserved;
		uint16 Type;
		uint16 Count;

		Directory.ReadLE(Reserved);
		Directory.ReadLE(Type);
		Directory.ReadLE(Count);

		if (Reserved != 0 || Type != 1 || Count == 0)
			return false;

		// Read bitmap entries
		m_Bitmaps.Clear();
		m_Bitmaps.Reserve(Count);

		for (int i = 0; i < Count; ++i)
		{
			uint32 Length;
			uint32 Offset;

			Directory.Seek(FSeekOrigin::CURRENT, 8);
			Directory.ReadLE(Length);
			Directory.ReadLE(Offset);

			if (fint(Offset) + Length > Size)
				return false;

			// Only embedded PNG is supported
			if (Length < sizeof(ICO_PNG_SIGNATURE) || !FMemory::IsEqual(Data.GetPtr() + Offset, ICO_PNG_SIGNATURE, sizeof(ICO_PNG_SIGNATURE)))
				continue;

			// Read bitmap
			FMemoryReader BitmapReader(Data.GetPtr() + Offset, Length);
			FBitmap Bitmap;
			if (!Bitmap.Read(BitmapReader))
				return false;

			m_Bitmaps.PushBack(FMove(Bitmap));
		}

		return m_Bitmaps.GetNum() > 0;
	}
	else
	{
		FBitmap Bitmap;
		if (!Bitmap.Read(rReader))
			return false;

		m_Bitmaps.Clear();
		m_Bitmaps.PushBack(FMove(Bitmap));

		return true;
	}
}

// ----------------------------------------------------------------
// Function:	GetClosestBitmap
// Description:	N/A
// ----------------------------------------------------------------
const FBitmap* FIcon::GetClosestBitmap(int Size) const
{
	const FBitmap* pLarger = nullptr;
	const FBitmap* pSmaller = nullptr;

	for (const FBitmap& Bitmap : m_Bitmaps)
	{
		const int Width = Bitmap.GetWidth();
		if (Width == Size)
			return &Bitmap;
		if (Width > Size && (pLarger == nullptr || Width < pLarger->GetWidth()))
			pLarger = &Bitmap;
		if (Width < Size && (pSmaller == nullptr || Width > pSmaller->GetWidth()))
			pSmaller = &Bitmap;
	}

	return pLarger != nullptr ? pLarger : pSmaller;
}
