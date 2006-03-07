// ----------------------------------------------------------------
// File: huffman.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_HUFFMAN
#define FRAMEWORK_HUFFMAN

#include "string.h"

//
// NMemory
//
namespace NFramework
{

	CString EncodeHuffmanString(const CString &);
	CString DecodeHuffmanString(const CString &);

}

#endif
