// ----------------------------------------------------------------
// File: codec_xor.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "codec_xor.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_Xor
//
F_CLASS_REGISTER(FCodec_Xor);

// ----------------------------------------------------------------
// Function:	Encode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_Xor::Encode(FReader& rIn, FWriter& rOut)
{
	return Apply(rIn, rOut);
}

// ----------------------------------------------------------------
// Function:	Decode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_Xor::Decode(FReader& rIn, FWriter& rOut)
{
	return Apply(rIn, rOut);
}

// ----------------------------------------------------------------
// Function:	Apply
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_Xor::Apply(FReader& rIn, FWriter& rOut) const
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 aBuffer[F_KIBIBYTES(4)];

	while (!rIn.IsEOF())
	{
		const fint nBytes = rIn.Read(aBuffer, sizeof(aBuffer));
		if (nBytes <= 0)
			break;

		for (fint i = 0; i < nBytes; i++)
			aBuffer[i] = uint8(aBuffer[i] ^ m_Key);

		if (rOut.Write(aBuffer, nBytes) != nBytes)
			return false;
	}

	return true;
}
