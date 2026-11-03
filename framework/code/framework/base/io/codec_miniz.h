// ----------------------------------------------------------------
// File: codec_miniz.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "codec.h"

// ----------------------------------------------------------------
// Class:		FCodec_MiniZ
// Description:	MiniZ compressor
// ----------------------------------------------------------------
class FCodec_MiniZ : public FCodec
{
	F_CLASS_DECLARE(FCodec_MiniZ, FCodec);

public:
	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;
};
