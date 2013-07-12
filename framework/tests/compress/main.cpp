#include <framework/base/file.h>
#include <framework/base/codec.h>
#include <framework/base/string.h>

using namespace NFramework;

int FMain(int nArgs, const char** ppArgs)
{
	if (nArgs < 3)
	{
		Sys_Trace("Usage:   compress <options> <infile> <outfile>\n");
		Sys_Trace("Options: e - encode\n");
		Sys_Trace("         d - decode\n");
		Sys_Trace("\n");
		return 1;
	}

	CBlockFileReader Reader(ppArgs[2]);
	CFileWriter Writer(ppArgs[3]);
	CString Options = ppArgs[1];

	if (!Reader.IsReady())
	{
		Sys_Trace("Failed to open '%s' for reading\n\n", ppArgs[2]);
		return 1;
	}

	if (!Writer.IsReady())
	{
		Sys_Trace("Failed to open '%s' for writing\n\n", ppArgs[3]);
		return 1;
	}

	CCodecHuffman Codec;

	if (Options.Find('e') != -1)
		Codec.Encode(Reader, Writer);
	else if (Options.Find('d') != -1)
		Codec.Decode(Reader, Writer);

	return 0;
}
