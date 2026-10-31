// ----------------------------------------------------------------
// File: unittest_textencoding.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/text/textencoding.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_TextEncoding
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_TextEncoding()
{
	// Test DecodeUtf8Codepoint
	{
		uint32 Codepoint = 0;

		if (FTextEncoding::DecodeUtf8Codepoint("A", Codepoint) != 1 || Codepoint != 'A')
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("", Codepoint) != 1 || Codepoint != 0)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xC3\xA9", Codepoint) != 2 || Codepoint != 0xE9)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xE2\x82\xAC", Codepoint) != 3 || Codepoint != 0x20AC)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xF0\x9F\x98\x80", Codepoint) != 4 || Codepoint != 0x1F600)
			return __LINE__;

		// A bare continuation byte or an invalid lead byte yields the replacement character
		if (FTextEncoding::DecodeUtf8Codepoint("\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xF8", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xFF", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Truncated sequences
		if (FTextEncoding::DecodeUtf8Codepoint("\xC3", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xE2\x82", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Overlong encodings must be rejected
		if (FTextEncoding::DecodeUtf8Codepoint("\xC0\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xE0\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FTextEncoding::DecodeUtf8Codepoint("\xF0\x80\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Surrogates are not valid UTF-8
		if (FTextEncoding::DecodeUtf8Codepoint("\xED\xA0\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Codepoints above U+10FFFF do not exist
		if (FTextEncoding::DecodeUtf8Codepoint("\xF5\x80\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
	}

	// Test GetUtf8PrevCodepointSize
	// Note: BytePos 0 is deliberately untested, it trips F_ASSERT(BytePos > 0)
	{
		// 'A' followed by a two byte and a three byte codepoint
		const char* pString = "A\xC3\xA9\xE2\x82\xAC";

		if (FTextEncoding::GetUtf8PrevCodepointSize(pString, 6) != 3)
			return __LINE__;
		if (FTextEncoding::GetUtf8PrevCodepointSize(pString, 3) != 2)
			return __LINE__;
		if (FTextEncoding::GetUtf8PrevCodepointSize(pString, 1) != 1)
			return __LINE__;
	}

	// Test ConvertCp437ToUtf8
	{
		// The lower half is ASCII with the glyphs of the text mode for the control characters, except the line break
		if (FTextEncoding::ConvertCp437ToUtf8("A\n\x01") != "A\n" "\xE2\x98\xBA")
			return __LINE__;
		if (FTextEncoding::ConvertCp437ToUtf8("\x0E" "x\x7F") != "\xE2\x99\xAB" "x" "\xE2\x8C\x82")
			return __LINE__;
		if (FTextEncoding::ConvertCp437ToUtf8("") != "")
			return __LINE__;

		// Every control character but the line break decodes to a glyph
		for (int Byte = 0x01; Byte < 0x80; Byte++)
		{
			if (Byte == '\n' || (Byte >= 0x20 && Byte < 0x7F))
				continue;

			const char aChar[2] = { char(Byte), 0 };
			const FString Utf8 = FTextEncoding::ConvertCp437ToUtf8(aChar);

			uint32 Codepoint = 0;
			if (FTextEncoding::DecodeUtf8Codepoint(Utf8.GetPtr(), Codepoint) != Utf8.GetLength() || Codepoint < 0x80 || Codepoint == 0xFFFD)
				return __LINE__;
		}

		// Two byte characters
		if (FTextEncoding::ConvertCp437ToUtf8("test" "\x86\x84\x94" "test") != "test" "\xC3\xA5\xC3\xA4\xC3\xB6" "test")
			return __LINE__;
		if (FTextEncoding::ConvertCp437ToUtf8("\x80\xFF") != "\xC3\x87\xC2\xA0")
			return __LINE__;

		// Three byte characters
		if (FTextEncoding::ConvertCp437ToUtf8("\xC4\xFE") != "\xE2\x94\x80\xE2\x96\xA0")
			return __LINE__;

		// Every upper half character decodes back to its own code point
		for (int Byte = 0x80; Byte < 0x100; Byte++)
		{
			const char aChar[2] = { char(Byte), 0 };
			const FString Utf8 = FTextEncoding::ConvertCp437ToUtf8(aChar);

			uint32 Codepoint = 0;
			if (FTextEncoding::DecodeUtf8Codepoint(Utf8.GetPtr(), Codepoint) != Utf8.GetLength() || Codepoint < 0x80 || Codepoint == 0xFFFD)
				return __LINE__;
		}
	}

	// Test ConvertLatin1ToUtf8
	{
		if (FTextEncoding::ConvertLatin1ToUtf8("A\n\x01") != "A\n\x01")
			return __LINE__;
		if (FTextEncoding::ConvertLatin1ToUtf8("test" "\xE5\xE4\xF6" "test") != "test" "\xC3\xA5\xC3\xA4\xC3\xB6" "test")
			return __LINE__;
		if (FTextEncoding::ConvertLatin1ToUtf8("\x80\xFF") != "\xC2\x80\xC3\xBF")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FTextEncoding", nullptr, FUnitTest_TextEncoding);
