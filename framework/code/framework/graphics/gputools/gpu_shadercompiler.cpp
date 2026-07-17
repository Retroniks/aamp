// ----------------------------------------------------------------
// File: gpu_shadercompiler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertymap.h>
#include <framework/base/container/propertyutil.h>
#include <framework/base/io/virtualfilesystem.h>
#include "gpu_shadercompiler.h"

// ----------------------------------------------------------------
// Function:	LoadSource
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::LoadSource(const FString& Filename, FGpuShaderSource& rShaderSource, FArray<FString>* pOutDependencies, const LDependencyCallback* pDependencyCallback)
{
	rShaderSource = {};
	rShaderSource.m_Language = FGpuShaderLanguage::GLSL;
	rShaderSource.m_Name = Filename;

	// Parse file
	FPropertyMap<FStringKey> PropertyMap;
	if (!FPropertyUtil::ParseText(Filename, PropertyMap, pDependencyCallback))
	{
		FLog::Warning("[FGpuShaderCompiler] Failed to parse shader source '%s'", Filename.GetPtr());
		return false;
	}

	FString HeaderSource;

	// Get content
	for (auto It = PropertyMap.GetIterator(); It.IsValid(); ++It)
	{
		if (It.GetKey() == "Flags")
		{
			const int nFlags = It->GetArrayLength();
			const auto* pFlags = It->GetArray();

			rShaderSource.m_Flags.SetNum(nFlags);
			for (int i = 0; i < nFlags; i++)
				pFlags[i].GetProperty().GetValue(rShaderSource.m_Flags[i]);
		}
		else if (It.GetKey() == "Header")
		{
			It->GetProperty().GetValue(HeaderSource);
		}
		else if (It.GetKey() == "VertexShader")
		{
			It->GetProperty().GetValue(rShaderSource.m_aSource[int(FGpuShaderStage::VERTEX)]);
		}
		else if (It.GetKey() == "FragmentShader")
		{
			It->GetProperty().GetValue(rShaderSource.m_aSource[int(FGpuShaderStage::FRAGMENT)]);
		}
		else if (It.GetKey() == "ComputeShader")
		{
			It->GetProperty().GetValue(rShaderSource.m_aSource[int(FGpuShaderStage::COMPUTE)]);
		}
		else
		{
			FLog::Error("[FGpuShaderCompiler] Unknown block '%s' in shader source '%s'", It.GetKey().GetPtr(), Filename.GetPtr());
			return false;
		}
	}

	// Resolve includes and add header
	if (!ResolveIncludes(Filename, HeaderSource, pOutDependencies, pDependencyCallback))
		return false;

	for (FString& rStageSource : rShaderSource.m_aSource)
	{
		if (rStageSource.IsNonEmpty())
		{
			if (!ResolveIncludes(Filename, rStageSource, pOutDependencies, pDependencyCallback))
				return false;

			rStageSource = HeaderSource + rStageSource;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileSource
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileSource(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats, FGpuShaderBinary& rBinary)
{
	rBinary.Initialize(Source, Formats);

	// Compile combinations
	const int nCombinations = 1 << Source.m_Flags.GetNum();
	for (int Combination = 0; Combination < nCombinations; Combination++)
	{
		for (const FGpuShaderFormat Format : Formats)
		{
			switch (Format)
			{
			case FGpuShaderFormat::OPENGL:
				if (!CompileShaderSource_GLSL_OpenGL(Source, Combination, rBinary))
				{
					FLog::Error("[FGpuShaderCompiler] Failed to compile shader source '%s' to OpenGL", Source.m_Name.GetPtr());
					return false;
				}
				break;
			case FGpuShaderFormat::SPIR_V:
				if (!CompileShaderSource_GLSL_Vulkan(Source, Combination, rBinary))
				{
					FLog::Error("[FGpuShaderCompiler] Failed to compile shader source '%s' to SPIR-V", Source.m_Name.GetPtr());
					return false;
				}
				break;
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CompileDirectory
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::CompileDirectory(const FString& Path, const FString& Pattern, const FArray<FGpuShaderFormat>& Formats, FArray<FGpuShaderBinary>& rShaderBinaries)
{
	const auto CollectPath = FPath::ConstructDirectory(Path) + FPath::ConstructFilename(Pattern);
	const auto Files = FVirtualFileSystem::CollectFiles(CollectPath);

	rShaderBinaries.Reserve(Files.GetNum());

	for (const auto& File : Files)
	{
		FGpuShaderSource Source;
		FGpuShaderBinary Binary;

		if (!LoadSource(File, Source))
			return false;
		if (!CompileSource(Source, Formats, Binary))
			return false;

		rShaderBinaries.PushBack(FMove(Binary));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ResolveIncludes
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuShaderCompiler::ResolveIncludes(const FString& Filename, FString& rShaderSource, FArray<FString>* pDependencies, const LDependencyCallback* pDependencyCallback)
{
	int iIncludeDirective;
	FString IncludeSource;

	while ((iIncludeDirective = rShaderSource.Find("#include")) != F_STRING_INVALID_POSITION)
	{
		const int iNewLine = rShaderSource.Find('\n', iIncludeDirective);
		F_ASSERT(iNewLine != F_STRING_INVALID_POSITION);

		FString IncludeFilename = rShaderSource.GetSubstring(iIncludeDirective, iNewLine);
		IncludeFilename.Replace("#include ", "");
		IncludeFilename.RemoveAll('"');
		IncludeFilename.RemoveAll('\r');

		FPath IncludePath = FPath::ConstructFilename(Filename);
		IncludePath.StripFilename();
		IncludePath.Concatenate(FPath::ConstructFilename(IncludeFilename));

		rShaderSource.RemoveRange(iIncludeDirective, iNewLine);

		if (pDependencyCallback != nullptr && !(*pDependencyCallback)(IncludePath.GetPosixString()))
			return false;

		// Read include source
		auto Reader = FVirtualFileSystem::OpenRead(IncludePath);
		if (!Reader)
		{
			FLog::Error("[FGpuShaderCompiler] Include file '%s' in '%s' not found.", IncludePath.GetPtr(), Filename.GetPtr());
			return false;
		}

		IncludeSource.SetLength((int)Reader->GetSize());
		Reader->Read(IncludeSource.GetPtr(), Reader->GetSize());

		// Track this header as a dependency
		if (pDependencies)
			pDependencies->PushBack(IncludePath.GetPosixString());

		// Resolve includes recursively
		if (!ResolveIncludes(IncludePath, IncludeSource, pDependencies, pDependencyCallback))
			return false;

		// Insert include source
		rShaderSource.InsertAt(iIncludeDirective, IncludeSource);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetFlagDefinesString
// Description:	N/A
// ----------------------------------------------------------------
FString FGpuShaderCompiler::GetFlagDefinesString(const FGpuShaderSource& Source, int Combination)
{
	FString DefineString;
	DefineString.Reserve(255);

	const int nFlags = Source.m_Flags.GetNum();
	for (int i = 0; i < nFlags; i++)
	{
		if (Combination & F_BIT(i))
		{
			DefineString += "#define ";
			DefineString += Source.m_Flags[i];
			DefineString += "\n";
		}
	}

	return DefineString;
}
