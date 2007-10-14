// ----------------------------------------------------------------
// File: stream.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STREAM
#define FRAMEWORK_STREAM

#include "base9.h"
#include "scoped_ptr.h"

// Read
class CInputStream
{
public:
	enum ESeekOrigin
	{
		S_SET,
		S_CURRENT
	};

	virtual ~CInputStream() { }

	virtual int		Read(void *pDest, int NumBytes) pure;
	virtual void	Seek(ESeekOrigin, int Offset) pure;
	virtual int		GetSize() pure;
	virtual int		GetPosition() pure;
	virtual bool	IsEOF() pure;

	template <typename T> T ReadNE() { T v; Read(&v, sizeof(T)); return v; } 
	template <typename T> T ReadLE() { return ByteSwapLEtoCPU(ReadNE<T>()); }
	template <typename T> T ReadBE() { return ByteSwapBEtoCPU(ReadNE<T>()); }

	template <typename T> T &ReadNE(T &v) { Read(&v, sizeof(T)); return v; }
	template <typename T> T &ReadLE(T &v) { ReadNE(v); v = ByteSwapLEtoCPU(v); return v; }
	template <typename T> T &ReadBE(T &v) { ReadNE(v); v = ByteSwapBEtoCPU(v); return v; }
};

// Write
class COutputStream
{
public:
	virtual ~COutputStream() { }
	virtual int Write(const void *pSrc, int NumBytes) pure;

	template <typename T> void Write(const T &v) { Write(&v, sizeof(T)); }
};

#endif
