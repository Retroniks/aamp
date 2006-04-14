#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/func/huffman.h>
#include <framework/func/stringio.h>
#include <framework/func/timer.h>

using namespace NFramework;

int32 FooMain(char *pCommandLine)
{
	CString Data;
	NFoo::CFileReader InFile("a");

	ReadFile(InFile, Data);

	CTimer Timer;
	Timer.Reset();

	// Encode
	CString EncodedData = EncodeHuffmanString(Data);
	CLog::Write("Encode Time: %f\n", Timer.GetElapsedSeconds_fp32());
	Timer.Reset();

	// Decode
	CString DecodedData = DecodeHuffmanString(EncodedData);
	CLog::Write("Decode Time: %f\n", Timer.GetElapsedSeconds_fp32());

	//
	CLog::Write("Result: %s\n", Data == DecodedData ? "correct" : "wrong");
	NFoo::CFileWriter OutFile("a.out");
	NFoo::CFileWriter OutFileEncoded("a.huff");
 	OutFile.Write(DecodedData.GetPointer(), DecodedData.GetLength());
	OutFileEncoded.Write(EncodedData.GetPointer(), EncodedData.GetLength());

	return 0;
}
