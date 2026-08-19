// ----------------------------------------------------------------
// File: unittest_streamutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/io/streamutil.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	CheckBOM
// Description:	Read the mark from a byte sequence and verify the resulting position
// ----------------------------------------------------------------
static bool CheckBOM(const void* pData, fint Size, FByteOrderMark Expected, fint ExpectedPosition)
{
	FMemoryReader Reader(pData, Size);

	return FStreamUtil::ReadBOM(Reader) == Expected && Reader.GetPosition() == ExpectedPosition;
}

// ----------------------------------------------------------------
// Function:	TestReadBOM_Marks
// Description:	Every mark is recognised and consumed
// ----------------------------------------------------------------
static int TestReadBOM_Marks()
{
	const uint8 aUTF8[] = { 0xEF, 0xBB, 0xBF, 'a' };
	if (!CheckBOM(aUTF8, sizeof(aUTF8), FByteOrderMark::UTF8, 3))
		return __LINE__;

	const uint8 aUTF16LE[] = { 0xFF, 0xFE, 'a', 0x00 };
	if (!CheckBOM(aUTF16LE, sizeof(aUTF16LE), FByteOrderMark::UTF16_LE, 2))
		return __LINE__;

	const uint8 aUTF16BE[] = { 0xFE, 0xFF, 0x00, 'a' };
	if (!CheckBOM(aUTF16BE, sizeof(aUTF16BE), FByteOrderMark::UTF16_BE, 2))
		return __LINE__;

	// UTF-16 LE is a prefix of UTF-32 LE, so the longer mark has to win
	const uint8 aUTF32LE[] = { 0xFF, 0xFE, 0x00, 0x00, 'a' };
	if (!CheckBOM(aUTF32LE, sizeof(aUTF32LE), FByteOrderMark::UTF32_LE, 4))
		return __LINE__;

	const uint8 aUTF32BE[] = { 0x00, 0x00, 0xFE, 0xFF, 'a' };
	if (!CheckBOM(aUTF32BE, sizeof(aUTF32BE), FByteOrderMark::UTF32_BE, 4))
		return __LINE__;

	// Plain text is left where it started
	const uint8 aNone[] = { 'D', ':', '/', 'a' };
	if (!CheckBOM(aNone, sizeof(aNone), FByteOrderMark::NONE, 0))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestReadBOM_ShortStreams
// Description:	A stream too short to hold the mark it resembles reports no mark
// ----------------------------------------------------------------
static int TestReadBOM_ShortStreams()
{
	const uint8 aBytes[] = { 0xEF, 0xBB, 0xBF, 0x00 };

	if (!CheckBOM(aBytes, 0, FByteOrderMark::NONE, 0))
		return __LINE__;

	if (!CheckBOM(aBytes, 1, FByteOrderMark::NONE, 0))
		return __LINE__;

	// Two of the three UTF-8 bytes is not a mark
	if (!CheckBOM(aBytes, 2, FByteOrderMark::NONE, 0))
		return __LINE__;

	// Truncated to the two bytes it shares with UTF-32 LE, this is a UTF-16 LE mark
	const uint8 aTruncatedUTF32LE[] = { 0xFF, 0xFE };
	if (!CheckBOM(aTruncatedUTF32LE, sizeof(aTruncatedUTF32LE), FByteOrderMark::UTF16_LE, 2))
		return __LINE__;

	// No two byte mark begins with two nulls, so a truncated UTF-32 BE mark is not a mark at all
	const uint8 aTruncatedUTF32BE[] = { 0x00, 0x00, 0xFE };
	if (!CheckBOM(aTruncatedUTF32BE, sizeof(aTruncatedUTF32BE), FByteOrderMark::NONE, 0))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestReadBOM_Position
// Description:	The mark is read relative to the starting position
// ----------------------------------------------------------------
static int TestReadBOM_Position()
{
	const uint8 aData[] = { 'x', 'y', 0xEF, 0xBB, 0xBF, 'z' };

	FMemoryReader Reader(aData, sizeof(aData));

	if (!Reader.Seek(FSeekOrigin::BEGIN, 2))
		return __LINE__;
	if (FStreamUtil::ReadBOM(Reader) != FByteOrderMark::UTF8 || Reader.GetPosition() != 5)
		return __LINE__;

	// Without a mark the position returns to where the read began rather than to the start of the stream
	if (!Reader.Seek(FSeekOrigin::BEGIN, 5))
		return __LINE__;
	if (FStreamUtil::ReadBOM(Reader) != FByteOrderMark::NONE || Reader.GetPosition() != 5)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestReadLine_Lines
// Description:	Both separators split lines and a blank line still counts as read
// ----------------------------------------------------------------
static int TestReadLine_Lines()
{
	const char aText[] = "first\r\n\nlast";

	FMemoryReader Reader(aText, sizeof(aText) - 1);
	FString Line;

	if (!FStreamUtil::ReadLine(Reader, Line) || Line != "first")
		return __LINE__;

	// A blank line reads successfully and yields an empty string
	if (!FStreamUtil::ReadLine(Reader, Line) || Line.IsNonEmpty())
		return __LINE__;

	// A final line without a trailing separator is still returned
	if (!FStreamUtil::ReadLine(Reader, Line) || Line != "last")
		return __LINE__;

	if (FStreamUtil::ReadLine(Reader, Line))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestReadLine_EndOfStream
// Description:	An exhausted stream reports no line and leaves the string empty
// ----------------------------------------------------------------
static int TestReadLine_EndOfStream()
{
	const char aEmpty[] = "";

	FMemoryReader Reader(aEmpty, 0);
	FString Line = "stale";

	if (FStreamUtil::ReadLine(Reader, Line))
		return __LINE__;
	if (Line.IsNonEmpty())
		return __LINE__;

	// Repeated calls at the end of the stream keep reporting no line
	if (FStreamUtil::ReadLine(Reader, Line))
		return __LINE__;

	return 0;
}

F_UNITTEST_REGISTER("FStreamUtil", "ReadBOM", TestReadBOM_Marks);
F_UNITTEST_REGISTER("FStreamUtil", "ReadBOMShortStreams", TestReadBOM_ShortStreams);
F_UNITTEST_REGISTER("FStreamUtil", "ReadBOMPosition", TestReadBOM_Position);
F_UNITTEST_REGISTER("FStreamUtil", "ReadLine", TestReadLine_Lines);
F_UNITTEST_REGISTER("FStreamUtil", "ReadLineEndOfStream", TestReadLine_EndOfStream);
