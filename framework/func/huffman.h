// ----------------------------------------------------------------
// File: huffman.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __HUFFMAN_H__
#define __HUFFMAN_H__

#include "string.h"

//
// NMemory
//
namespace NFramework
{

	CString Huffman_Encode(const CString &);
	CString Huffman_Decode(const CString &);

}

#endif
