// ----------------------------------------------------------------
// File: codec_miniz.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <sdk/miniz/miniz.h>
#include <framework/base/io/serialize.h>
#include "codec_miniz.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_MiniZ
//
F_CLASS_REGISTER(FCodec_MiniZ);

// ----------------------------------------------------------------
// Function:	Encode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_MiniZ::Encode(FReader& rIn, FWriter& rOut)
{
	const int BufferSize = F_KIBIBYTES(64);

	FFixedArray<uint8> InputBuffer(BufferSize);
	FFixedArray<uint8> OutputBuffer(BufferSize);

	int Status;
	mz_stream Stream;
	FMemory::Zero(Stream);
	Stream.next_out = OutputBuffer.GetPtr();
	Stream.avail_out = BufferSize;

	if (mz_deflateInit(&Stream, MZ_DEFAULT_LEVEL) != MZ_OK)
		return false;

	while (true)
	{
		if (Stream.avail_in == 0)
		{
			Stream.next_in = InputBuffer.GetPtr();
			Stream.avail_in = (unsigned int)rIn.Read(InputBuffer.GetPtr(), BufferSize);
		}

		Status = mz_deflate(&Stream, rIn.IsEOF() ? MZ_FINISH : MZ_NO_FLUSH);

		if (Status == MZ_STREAM_END || Stream.avail_out == 0)
		{
			rOut.Write(OutputBuffer.GetPtr(), BufferSize - Stream.avail_out);
			Stream.next_out = OutputBuffer.GetPtr();
			Stream.avail_out = BufferSize;
		}
		if (Status == MZ_STREAM_END)
			break;
		if (Status != MZ_OK)
			return false;
	}

	mz_deflateEnd(&Stream);

	return true;
}

// ----------------------------------------------------------------
// Function:	Decode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_MiniZ::Decode(FReader& rIn, FWriter& rOut)
{
	const int BufferSize = F_KIBIBYTES(64);

	FFixedArray<uint8> InputBuffer(BufferSize);
	FFixedArray<uint8> OutputBuffer(BufferSize);

	int Status;
	mz_stream Stream;
	FMemory::Zero(Stream);
	Stream.next_out = OutputBuffer.GetPtr();
	Stream.avail_out = BufferSize;

	if (mz_inflateInit(&Stream) != MZ_OK)
		return false;

	while (true)
	{
		if (Stream.avail_in == 0)
		{
			Stream.next_in = InputBuffer.GetPtr();
			Stream.avail_in = (unsigned int)rIn.Read(InputBuffer.GetPtr(), BufferSize);
		}

		Status = mz_inflate(&Stream, MZ_SYNC_FLUSH);

		if (Status == MZ_STREAM_END || Stream.avail_out == 0)
		{
			rOut.Write(OutputBuffer.GetPtr(), BufferSize - Stream.avail_out);
			Stream.next_out = OutputBuffer.GetPtr();
			Stream.avail_out = BufferSize;
		}
		if (Status == MZ_STREAM_END)
			break;
		if (Status != MZ_OK)
			return false;
	}

	mz_inflateEnd(&Stream);

	return true;
}
