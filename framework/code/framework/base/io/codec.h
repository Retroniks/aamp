// ----------------------------------------------------------------
// File: codec.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/io/stream.h>

// ----------------------------------------------------------------
// Class:		FCodec
// Description:	Coder/decoder base class
// ----------------------------------------------------------------
class FCodec : public FClass
{
	F_CLASS_DECLARE(FCodec, FClass);

public:
	virtual bool Encode(FReader&, FWriter&) pure;
	virtual bool Decode(FReader&, FWriter&) pure;
};
