// ----------------------------------------------------------------
// File: codec_xor.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "codec.h"

// ----------------------------------------------------------------
// Class:		FCodec_Xor
// Description:	Hides data from casual inspection
// ----------------------------------------------------------------
class FCodec_Xor : public FCodec
{
	F_CLASS_DECLARE(FCodec_Xor, FCodec);

	static constexpr uint8 DEFAULT_KEY = 0xA5;

public:
	FCodec_Xor() : m_Key(DEFAULT_KEY) { }
	explicit FCodec_Xor(uint8 Key) : m_Key(Key) { }

	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;

private:
	// Encoding and decoding are the same operation
	bool Apply(FReader&, FWriter&) const;

private:
	uint8 m_Key;
};
