// ----------------------------------------------------------------
// File: unittest_stream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/stream.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/io/blockstream.h>
#include <framework/base/io/bitstream.h>
#include <framework/base/memory/memory.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_MemoryStream
// Description:	Test FMemoryWriter and FMemoryReader
// ----------------------------------------------------------------
static int FUnitTest_MemoryStream()
{
	// Basic write and read
	{
		FMemoryWriter w;
		if (!w.IsReady()) return __LINE__;
		if (w.GetSize() != 0) return __LINE__;
		if (w.GetPosition() != 0) return __LINE__;

		w.WriteLE(uint32(0xDEADBEEF));
		w.WriteLE(uint16(0x1234));
		w.WriteLE(uint8(0xFF));

		if (w.GetSize() != 7) return __LINE__;
		if (w.GetPosition() != 7) return __LINE__;

		FMemoryReader r(w);
		if (!r.IsReady()) return __LINE__;
		if (r.GetSize() != 7) return __LINE__;
		if (r.GetPosition() != 0) return __LINE__;
		if (r.IsEOF()) return __LINE__;

		uint32 v32 = 0;
		uint16 v16 = 0;
		uint8 v8 = 0;
		if (!r.ReadLE(v32) || v32 != 0xDEADBEEF) return __LINE__;
		if (!r.ReadLE(v16) || v16 != 0x1234) return __LINE__;
		if (!r.ReadLE(v8) || v8 != 0xFF) return __LINE__;

		if (!r.IsEOF()) return __LINE__;
		if (r.GetPosition() != 7) return __LINE__;
	}

	// Reader seek
	{
		FMemoryWriter w;
		w.WriteLE(uint32(1));
		w.WriteLE(uint32(2));
		w.WriteLE(uint32(3));

		FMemoryReader r(w);

		if (!r.Seek(FSeekOrigin::BEGIN, 4)) return __LINE__;
		if (r.GetPosition() != 4) return __LINE__;
		uint32 v = 0;
		if (!r.ReadLE(v) || v != 2) return __LINE__;

		if (!r.Seek(FSeekOrigin::CURRENT, -8)) return __LINE__;
		if (!r.ReadLE(v) || v != 1) return __LINE__;

		if (!r.Seek(FSeekOrigin::END, -4)) return __LINE__;
		if (!r.ReadLE(v) || v != 3) return __LINE__;
	}

	// Writer seek (position tracking)
	{
		FMemoryWriter w;
		w.WriteLE(uint32(0));
		if (w.GetPosition() != 4) return __LINE__;

		w.Seek(FSeekOrigin::BEGIN, 0);
		if (w.GetPosition() != 0) return __LINE__;

		w.Seek(FSeekOrigin::END, 0);
		if (w.GetPosition() != 4) return __LINE__;

		w.Seek(FSeekOrigin::CURRENT, -2);
		if (w.GetPosition() != 2) return __LINE__;
	}

	// Clear and re-use
	{
		FMemoryWriter w;
		w.WriteLE(uint32(42));
		if (w.GetSize() != 4) return __LINE__;

		w.Clear();
		if (w.GetSize() != 0) return __LINE__;
		if (w.GetPosition() != 0) return __LINE__;

		w.WriteLE(uint32(99));
		FMemoryReader r(w);
		uint32 v = 0;
		if (!r.ReadLE(v) || v != 99) return __LINE__;
	}

	// Construct from raw pointer
	{
		const uint8 Data[] = { 0x01, 0x02, 0x03, 0x04 };
		FMemoryReader r(Data, sizeof(Data));
		if (!r.IsReady()) return __LINE__;
		if (r.GetSize() != 4) return __LINE__;

		uint8 v = 0;
		if (!r.ReadNE(v) || v != 0x01) return __LINE__;
		if (!r.ReadNE(v) || v != 0x02) return __LINE__;
		if (!r.ReadNE(v) || v != 0x03) return __LINE__;
		if (!r.ReadNE(v) || v != 0x04) return __LINE__;
		if (!r.IsEOF()) return __LINE__;
	}

	// Format hash: same extension -> same hash, different extension -> different hash
	{
		const uint8 Dummy = 0;
		FMemoryReader rPng1(&Dummy, 1, "test.png");
		FMemoryReader rPng2(&Dummy, 1, "other.png");
		FMemoryReader rJpg(&Dummy, 1, "image.jpg");

		if (rPng1.GetFormatHash() == 0) return __LINE__;
		if (rPng1.GetFormatHash() != rPng2.GetFormatHash()) return __LINE__;
		if (rPng1.GetFormatHash() == rJpg.GetFormatHash()) return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FMemoryStream", nullptr, FUnitTest_MemoryStream);

// ----------------------------------------------------------------
// Function:	FUnitTest_StreamReadTo
// Description:	Test FReader::ReadTo
// ----------------------------------------------------------------
static int FUnitTest_StreamReadTo()
{
	const int DataSize = 1024;
	uint8 aData[DataSize];
	for (int i = 0; i < DataSize; i++)
		aData[i] = uint8(i * 7 + 3);

	FMemoryWriter Source;
	Source.Write(aData, DataSize);

	FMemoryReader Reader(Source);
	FMemoryWriter Dest;

	const fint nRead = Reader.ReadTo(Dest, DataSize);
	if (nRead != DataSize) return __LINE__;
	if (Dest.GetSize() != DataSize) return __LINE__;
	if (FMemory::Compare(Dest.GetPtr(), aData, DataSize) != 0) return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FReader::ReadTo", nullptr, FUnitTest_StreamReadTo);

// ----------------------------------------------------------------
// Function:	FUnitTest_MemoryWriterWriteTo
// Description:	Test FMemoryWriter::WriteTo
// ----------------------------------------------------------------
static int FUnitTest_MemoryWriterWriteTo()
{
	// Writer that accepts a limited number of bytes
	class LLimitedWriter : public FWriter
	{
	public:
		explicit LLimitedWriter(fint Capacity) : m_Capacity(Capacity) {}

		virtual fint Write(const void*, fint nBytes) override
		{
			const fint nWritten = FMin(nBytes, m_Capacity - m_Position);
			m_Position += nWritten;

			return nWritten;
		}
		virtual void Flush() override { }
		virtual bool IsReady() const override { return true; }
		virtual fint GetPosition() const override { return m_Position; }

	private:
		fint m_Capacity;
		fint m_Position = 0;
	};

	FMemoryWriter Source;
	Source.WriteLE(uint32(0xDEADBEEF));
	Source.WriteLE(uint16(0x1234));

	// Appends the whole buffer after existing data
	{
		FMemoryWriter Dest;
		Dest.WriteLE(uint8(0xFF));
		if (!Source.WriteTo(Dest)) return __LINE__;
		if (Dest.GetSize() != 7) return __LINE__;
		if (Dest.GetPtr()[0] != 0xFF) return __LINE__;
		if (FMemory::Compare(Dest.GetPtr() + 1, Source.GetPtr(), 6) != 0) return __LINE__;
	}

	// An empty buffer writes nothing and succeeds
	{
		const FMemoryWriter Empty;
		FMemoryWriter Dest;
		if (!Empty.WriteTo(Dest)) return __LINE__;
		if (Dest.GetSize() != 0) return __LINE__;
	}

	// A short write fails
	{
		LLimitedWriter Dest(5);
		if (Source.WriteTo(Dest)) return __LINE__;
		if (Dest.GetPosition() != 5) return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FMemoryWriter::WriteTo", nullptr, FUnitTest_MemoryWriterWriteTo);

// ----------------------------------------------------------------
// Function:	FUnitTest_BlockStream
// Description:	Test FBlockReader and FBlockWriter
// ----------------------------------------------------------------
static int FUnitTest_BlockStream()
{
	// Small data round-trip (fits in one buffer pass)
	{
		const int DataSize = 256;
		uint8 aData[DataSize];
		for (int i = 0; i < DataSize; i++)
			aData[i] = uint8(i);

		FMemoryWriter MemWriter;
		{
			FBlockWriter BlockWriter(MemWriter);
			BlockWriter.Write(aData, DataSize);
		} // Destructor flushes

		if (MemWriter.GetSize() != DataSize) return __LINE__;

		FMemoryReader MemReader(MemWriter);
		FBlockReader BlockReader(MemReader);

		uint8 aResult[DataSize] = {};
		if (BlockReader.Read(aResult, DataSize) != DataSize) return __LINE__;
		if (FMemory::Compare(aResult, aData, DataSize) != 0) return __LINE__;
		if (!BlockReader.IsEOF()) return __LINE__;
	}

	// Large data round-trip (multiple buffer passes, exceeds 64 KiB buffer)
	{
		const int DataSize = F_KIBIBYTES(256);
		uint8* pData = new uint8[DataSize];
		uint8* pResult = new uint8[DataSize];

		for (int i = 0; i < DataSize; i++)
			pData[i] = uint8(i * 3 + 7);

		FMemoryWriter MemWriter;
		{
			FBlockWriter BlockWriter(MemWriter);
			BlockWriter.Write(pData, DataSize);
		}

		FMemoryReader MemReader(MemWriter);
		FBlockReader BlockReader(MemReader);
		BlockReader.Read(pResult, DataSize);

		const bool bMatch = FMemory::Compare(pResult, pData, DataSize) == 0;
		delete[] pData;
		delete[] pResult;

		if (!bMatch) return __LINE__;
	}

	// GetPosition tracks correctly
	{
		FMemoryWriter MemWriter;
		{
			FBlockWriter BlockWriter(MemWriter);
			uint32 v = 1; BlockWriter.WriteLE(v);
			v = 2; BlockWriter.WriteLE(v);
			v = 3; BlockWriter.WriteLE(v);
		}

		FMemoryReader MemReader(MemWriter);
		FBlockReader BlockReader(MemReader);

		if (BlockReader.GetPosition() != 0) return __LINE__;
		uint32 v = 0;
		BlockReader.ReadLE(v);
		if (BlockReader.GetPosition() != 4) return __LINE__;
		BlockReader.ReadLE(v);
		if (BlockReader.GetPosition() != 8) return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FBlockStream", nullptr, FUnitTest_BlockStream);

// ----------------------------------------------------------------
// Function:	FUnitTest_BitStream
// Description:	Test FBitReader and FBitWriter
// ----------------------------------------------------------------
static int FUnitTest_BitStream()
{
	// Bit-by-bit round-trip with trail bits
	{
		const int aBits[] = { 1, 0, 1, 1, 0, 0, 1, 0, 1, 1 };
		const int nBits = 10;

		FBitWriter BitWriter;
		for (int i = 0; i < nBits; i++)
			BitWriter.WriteBit(aBits[i]);

		FMemoryWriter MemWriter;
		BitWriter.Flush(MemWriter, true);

		// 10 bits = 1 full byte + 2 bits into second byte -> 6 trail bits
		FMemoryReader MemReader(MemWriter);
		uint8 nTrailBits = 0;
		if (!MemReader.ReadNE(nTrailBits)) return __LINE__;
		if (nTrailBits != 6) return __LINE__;

		FBitReader BitReader(MemReader, nTrailBits);
		for (int i = 0; i < nBits; i++)
		{
			if (BitReader.IsEOF()) return __LINE__;
			if (BitReader.ReadBit() != aBits[i]) return __LINE__;
		}
		if (!BitReader.IsEOF()) return __LINE__;
	}

	// Byte-aligned round-trip (exercises fast path in ReadByte/WriteByte)
	{
		const uint8 aBytes[] = { 0xDE, 0xAD, 0xBE, 0xEF };

		FBitWriter BitWriter;
		for (int i = 0; i < 4; i++)
			BitWriter.WriteByte(aBytes[i]);

		FMemoryWriter MemWriter;
		BitWriter.Flush(MemWriter, true);

		FMemoryReader MemReader(MemWriter);
		uint8 nTrailBits = 0;
		if (!MemReader.ReadNE(nTrailBits)) return __LINE__;
		if (nTrailBits != 0) return __LINE__;  // 32 bits = exactly 4 bytes, no trail

		FBitReader BitReader(MemReader, nTrailBits);
		for (int i = 0; i < 4; i++)
		{
			if (BitReader.IsEOF()) return __LINE__;
			if (BitReader.ReadByte() != aBytes[i]) return __LINE__;
		}
		if (!BitReader.IsEOF()) return __LINE__;
	}

	// Unaligned byte round-trip (exercises slow path in ReadByte/WriteByte)
	{
		FBitWriter BitWriter;
		BitWriter.WriteBit(1);		// misalign by 1 bit
		BitWriter.WriteByte(0xAB);	// written across two bytes (slow path)
		BitWriter.WriteBit(0);		// trailing bit

		FMemoryWriter MemWriter;
		BitWriter.Flush(MemWriter, true);

		FMemoryReader MemReader(MemWriter);
		uint8 nTrailBits = 0;
		MemReader.ReadNE(nTrailBits);

		FBitReader BitReader(MemReader, nTrailBits);
		if (BitReader.ReadBit() != 1) return __LINE__;
		if (BitReader.ReadByte() != 0xAB) return __LINE__;
		if (BitReader.ReadBit() != 0) return __LINE__;
		if (!BitReader.IsEOF()) return __LINE__;
	}

	// IsEOF with non-zero trail bits
	{
		FBitWriter BitWriter;
		BitWriter.WriteBit(1);
		BitWriter.WriteBit(0);
		BitWriter.WriteBit(1); // 3 bits -> 5 trail bits

		FMemoryWriter MemWriter;
		BitWriter.Flush(MemWriter, true);

		FMemoryReader MemReader(MemWriter);
		uint8 nTrailBits = 0;
		MemReader.ReadNE(nTrailBits);
		if (nTrailBits != 5) return __LINE__;

		FBitReader BitReader(MemReader, nTrailBits);
		if (BitReader.IsEOF()) return __LINE__;
		if (BitReader.ReadBit() != 1) return __LINE__;
		if (BitReader.ReadBit() != 0) return __LINE__;
		if (BitReader.ReadBit() != 1) return __LINE__;
		if (!BitReader.IsEOF()) return __LINE__;
	}

	// Bulk read via Read() interface
	{
		const uint8 aData[] = { 0x11, 0x22, 0x33, 0x44 };

		FBitWriter BitWriter;
		for (int i = 0; i < 4; i++)
			BitWriter.WriteByte(aData[i]);

		FMemoryWriter MemWriter;
		BitWriter.Flush(MemWriter, false);  // no trail byte, exact bytes

		FMemoryReader MemReader(MemWriter);
		FBitReader BitReader(MemReader, 0);

		uint8 aResult[4] = {};
		if (BitReader.Read(aResult, 4) != 4) return __LINE__;
		if (FMemory::Compare(aResult, aData, 4) != 0) return __LINE__;
		if (!BitReader.IsEOF()) return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FBitStream", nullptr, FUnitTest_BitStream);
