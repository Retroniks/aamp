// ----------------------------------------------------------------
// File: codec_rle.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "codec.h"

// ----------------------------------------------------------------
// Class:		FCodec_RLE
// Description:	Run-length compressor
// ----------------------------------------------------------------
class FCodec_RLE : public FCodec
{
	F_CLASS_DECLARE(FCodec_RLE, FCodec);

public:
	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;

private:
	void EncodeWriteRun(FWriter&, uint8 Byte, uint8 Count);
};
