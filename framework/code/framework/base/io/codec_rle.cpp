// ----------------------------------------------------------------
// File: codec_rle.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/serialize.h>
#include "codec_rle.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_RLE
//
F_CLASS_REGISTER(FCodec_RLE);

static constexpr uint8 RLE_LEAD = 3;

// ----------------------------------------------------------------
// Function:	EncodeWriteRun
// Description:	N/A
// ----------------------------------------------------------------
void FCodec_RLE::EncodeWriteRun(FWriter& rOut, uint8 Byte, uint8 Count)
{
	for (int i = FMin(Count, RLE_LEAD); i--;)
		rOut << Byte;

	if (Count >= RLE_LEAD)
		rOut << Count;
}

// ----------------------------------------------------------------
// Function:	Encode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_RLE::Encode(FReader& rIn, FWriter& rOut)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 PrevByte = 0;
	uint8 PrevCount = 0;

	while (!rIn.IsEOF())
	{
		rIn >> Byte;

		if (Byte != PrevByte || PrevCount == 255)
		{
			EncodeWriteRun(rOut, PrevByte, PrevCount);
			PrevByte = Byte;
			PrevCount = 0;
		}

		PrevCount++;
	}

	EncodeWriteRun(rOut, PrevByte, PrevCount);

	return true;
}

// ----------------------------------------------------------------
// Function:	Decode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_RLE::Decode(FReader& rIn, FWriter& rOut)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 Count = 0;
	uint8 PrevByte = 0;

	while (!rIn.IsEOF())
	{
		rIn >> Byte;
		rOut << Byte;

		if (Byte != PrevByte)
		{
			PrevByte = Byte;
			Count = 1;
		}
		else if (++Count == RLE_LEAD)
		{
			rIn >> Count;
			F_ASSERT(Count >= RLE_LEAD);

			while (Count-- > RLE_LEAD)
				rOut << Byte;

			Count = 0;
		}
	}

	return true;
}
