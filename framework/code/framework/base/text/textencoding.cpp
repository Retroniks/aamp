// ----------------------------------------------------------------
// File: textencoding.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "textencoding.h"

// ----------------------------------------------------------------
// Function:	DecodeUtf8Codepoint
// Description:	Decodes one UTF-8 codepoint and returns bytes consumed (1-4)
// ----------------------------------------------------------------
int FTextEncoding::DecodeUtf8Codepoint(const char* pStr, uint32& rCodepoint)
{
	const uint8 B0 = uint8(pStr[0]);

	if (B0 < 0x80)
	{
		// Single-byte (ASCII)
		rCodepoint = B0;
		return 1;
	}
	else if ((B0 & 0xE0) == 0xC0)
	{
		// Two-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		if ((B1 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x1F) << 6 | uint32(B1 & 0x3F);
			if (Codepoint >= 0x80)
			{
				rCodepoint = Codepoint;
				return 2;
			}
		}
	}
	else if ((B0 & 0xF0) == 0xE0)
	{
		// Three-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		const uint8 B2 = uint8(pStr[2]);
		if ((B1 & 0xC0) == 0x80 && (B2 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x0F) << 12 | uint32(B1 & 0x3F) << 6 | uint32(B2 & 0x3F);
			if (Codepoint >= 0x800 && (Codepoint < 0xD800 || Codepoint > 0xDFFF))
			{
				rCodepoint = Codepoint;
				return 3;
			}
		}
	}
	else if ((B0 & 0xF8) == 0xF0)
	{
		// Four-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		const uint8 B2 = uint8(pStr[2]);
		const uint8 B3 = uint8(pStr[3]);
		if ((B1 & 0xC0) == 0x80 && (B2 & 0xC0) == 0x80 && (B3 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x07) << 18 | uint32(B1 & 0x3F) << 12 | uint32(B2 & 0x3F) << 6 | uint32(B3 & 0x3F);
			if (Codepoint >= 0x10000 && Codepoint <= 0x10FFFF)
			{
				rCodepoint = Codepoint;
				return 4;
			}
		}
	}

	// Invalid sequence — emit replacement character and skip one byte
	rCodepoint = 0xFFFD;
	return 1;
}

// ----------------------------------------------------------------
// Function:	GetUtf8PrevCodepointSize
// Description:	Returns byte size of the UTF-8 codepoint before BytePos
// ----------------------------------------------------------------
int FTextEncoding::GetUtf8PrevCodepointSize(const char* pStr, int BytePos)
{
	F_ASSERT(BytePos > 0);
	int Size = 0;
	do
	{
		Size++;
		BytePos--;
	}
	while (BytePos > 0 && (uint8(pStr[BytePos]) & 0xC0) == 0x80);
	return Size;
}
