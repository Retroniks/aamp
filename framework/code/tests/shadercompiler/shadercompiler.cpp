// ----------------------------------------------------------------
// File: shadercompiler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/container/path.h>
#include <framework/base/container/staticstring.h>
#include <framework/base/container/string.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/log/log.h>
#include <framework/base/text/commandline.h>
#include <framework/graphics/gputools/gpu_shadercompiler.h>

#define SHADER_SOURCE_PATTERN	"*.fshader"
#define SHADER_BINARY_EXTENSION	"fshaderbin"

// ----------------------------------------------------------------
// Command line definitions
// ----------------------------------------------------------------
static constexpr FCommandLineSwitchDef SHADERCOMPILER_SWITCH_OUTPUT = { 'o', "output", "Output directory (default: next to each source)", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef SHADERCOMPILER_SWITCH_FORMATS = { 'f', "formats", "Comma separated formats: opengl, spirv, spirv_sdl (default: all)", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef SHADERCOMPILER_SWITCH_QUIET = { 'q', "quiet", "Only print errors and the summary", 0 };
static constexpr FCommandLineSwitchDef SHADERCOMPILER_SWITCH_HELP = { 'h', "help", "Show this help message", 0 };

// ----------------------------------------------------------------
// Function:	PrintUsage
// Description:	N/A
// ----------------------------------------------------------------
static void PrintUsage(FCommandLine& rCmdLine)
{
	FLog::Print("Offline shader compiler, writes precompiled shader binaries (." SHADER_BINARY_EXTENSION ")\n\n");
	FLog::Print("Usage: shadercompiler [<SWITCHES>] <" SHADER_SOURCE_PATTERN " file or directory> [...]\n\n");
	rCmdLine.PrintHelp();
	FLog::Print("\nPaths are relative to the working directory\n");
	FLog::Print("\nExamples:\n");
	FLog::Print("  shadercompiler source\\data\\shader\n");
	FLog::Print("  shadercompiler -o=out gui.fshader blit.fshader\n");
	FLog::Print("  shadercompiler -f=opengl,spirv source\\data\\shader\n");
}

// ----------------------------------------------------------------
// Function:	ParseFormats
// Description:	Parse a comma separated list of format names
// ----------------------------------------------------------------
static bool ParseFormats(const FString& Value, FArray<FGpuShaderFormat>& rFormats)
{
	struct LFormatName
	{
		const char* m_pName;
		FGpuShaderFormat m_Format;
	};
	static constexpr LFormatName FORMAT_NAMES[] =
	{
		{ "opengl", FGpuShaderFormat::OPENGL },
		{ "spirv", FGpuShaderFormat::SPIR_V },
		{ "spirv_sdl", FGpuShaderFormat::SPIR_V_SDL },
	};

	FArray<FString> Names;
	Value.Split(Names, ',');
	for (const FString& Name : Names)
	{
		bool bFound = false;
		for (const LFormatName& FormatName : FORMAT_NAMES)
		{
			if (Name.CompareCaseInsensitive(FString(FormatName.m_pName)) != 0)
				continue;

			bFound = true;
			if (!rFormats.Find(FormatName.m_Format).IsValid())
				rFormats.PushBack(FormatName.m_Format);
			break;
		}

		if (!bFound)
		{
			FLog::Error("Unknown format '%s'", Name.GetPtr());
			return false;
		}
	}

	return rFormats.GetNum() > 0;
}

// ----------------------------------------------------------------
// Function:	CollectSources
// Description:	Expand directories to the shader sources they contain
// ----------------------------------------------------------------
static bool CollectSources(const FArray<FStaticString>& Arguments, FArray<FPath>& rSources)
{
	for (const FStaticString& Argument : Arguments)
	{
		const FString Name = FString(Argument.GetPtr());

		if (FVirtualFileSystem::DirectoryExists(Name))
		{
			const auto Files = FVirtualFileSystem::CollectFiles(FPath::ConstructDirectory(Name) + FPath::ConstructFilename(SHADER_SOURCE_PATTERN));
			if (Files.GetNum() == 0)
				FLog::Warning("No " SHADER_SOURCE_PATTERN " files found in '%s'", Name.GetPtr());

			for (const FPath& File : Files)
				rSources.PushBack(File);
		}
		else if (FVirtualFileSystem::FileExists(Name))
		{
			rSources.PushBack(FPath::ConstructFilename(Name));
		}
		else
		{
			FLog::Error("'%s' is not a file or directory", Name.GetPtr());
			return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileSource
// Description:	Compile a shader source for all formats and write the binary
// ----------------------------------------------------------------
static bool CompileSource(FGpuShaderCompiler& rCompiler, const FPath& SourcePath, const FPath& OutputDirectory, const FArray<FGpuShaderFormat>& Formats, bool bQuiet)
{
	FGpuShaderSource Source;
	FGpuShaderBinary Binary;
	if (!rCompiler.LoadSource(SourcePath, Source))
		return false;
	if (!rCompiler.CompileSource(Source, Formats, Binary))
		return false;

	FPath OutputPath = FPath::ConstructFilename(SourcePath.GetFilenameWithoutExtension());
	OutputPath.SetFileExtension(SHADER_BINARY_EXTENSION);
	OutputPath = (OutputDirectory.IsEmpty() ? SourcePath.GetDirectories() : OutputDirectory) + OutputPath;

	FUniquePtr<FWriter> Writer = FVirtualFileSystem::OpenWrite(OutputPath);
	if (Writer == nullptr)
	{
		FLog::Error("Failed to open '%s' for writing", OutputPath.GetPtr());
		return false;
	}

	*Writer << Binary;
	Writer->Flush();
	if (!Writer->IsReady())
	{
		FLog::Error("Failed to write '%s'", OutputPath.GetPtr());
		return false;
	}

	if (!bQuiet)
		FLog::Print("%s -> %s\n", SourcePath.GetPtr(), OutputPath.GetPtr());

	return true;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	Application entry point
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	FCommandLine CmdLine;
	CmdLine.RegisterSwitch(SHADERCOMPILER_SWITCH_OUTPUT);
	CmdLine.RegisterSwitch(SHADERCOMPILER_SWITCH_FORMATS);
	CmdLine.RegisterSwitch(SHADERCOMPILER_SWITCH_QUIET);
	CmdLine.RegisterSwitch(SHADERCOMPILER_SWITCH_HELP);

	const bool bParsed = CmdLine.Parse(nArgs, ppArgs);
	const bool bHelp = CmdLine.HasSwitch(SHADERCOMPILER_SWITCH_HELP);
	const bool bQuiet = CmdLine.HasSwitch(SHADERCOMPILER_SWITCH_QUIET);
	const FArray<FStaticString>& Arguments = CmdLine.GetExecutableArguments();

	if (!bParsed || bHelp || Arguments.GetNum() == 0)
	{
		PrintUsage(CmdLine);
		return bParsed && bHelp ? 0 : 1;
	}

	FArray<FGpuShaderFormat> Formats;
	FString FormatsValue;
	if (CmdLine.GetSwitchValue(SHADERCOMPILER_SWITCH_FORMATS, FormatsValue))
	{
		if (!ParseFormats(FormatsValue, Formats))
		{
			FLog::Error("Invalid --formats value '%s'", FormatsValue.GetPtr());
			return 1;
		}
	}
	else
	{
		Formats = { FGpuShaderFormat::OPENGL, FGpuShaderFormat::SPIR_V, FGpuShaderFormat::SPIR_V_SDL };
	}

	FPath OutputDirectory;
	FString OutputValue;
	if (CmdLine.GetSwitchValue(SHADERCOMPILER_SWITCH_OUTPUT, OutputValue))
	{
		OutputDirectory = FPath::ConstructDirectory(OutputValue);
		if (!OutputDirectory.CreateDirectoriesOnDisk())
		{
			FLog::Error("Failed to create output directory '%s'", OutputDirectory.GetPtr());
			return 1;
		}
	}

	if (!FVirtualFileSystem::MountCWD(true))
	{
		FLog::Error("Failed to mount the working directory");
		return 1;
	}

	FArray<FPath> Sources;
	if (!CollectSources(Arguments, Sources))
		return 1;

	FGpuShaderCompiler Compiler;
	int nFailed = 0;
	for (const FPath& Source : Sources)
	{
		if (!CompileSource(Compiler, Source, OutputDirectory, Formats, bQuiet))
		{
			FLog::Error("Failed to compile '%s'", Source.GetPtr());
			nFailed++;
		}
	}

	FLog::Print("%d shader(s) compiled, %d failed\n", Sources.GetNum() - nFailed, nFailed);

	return nFailed == 0 ? 0 : 1;
}
