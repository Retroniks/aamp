// ----------------------------------------------------------------
// File: gpu_opengl_programcontext.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/file.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/stream/filesystem.h>
#include <framework/base/container/map.h>
#include <framework/base/container/path.h>
#include <framework/base/container/propertytree.h>
#include <framework/gpu/gpu_context.h>
#include <framework/gpu/gpu_program.h>

// ----------------------------------------------------------------
// Class:		FGpuProgram_OpenGL
// Description: N/A
// ----------------------------------------------------------------
class FGpuProgram_OpenGL : public FGpuProgram
{
public:
	FGpuProgram_OpenGL(GLuint hProgram) : m_hProgram(hProgram) { }
	~FGpuProgram_OpenGL();

	void Load(const FString& Filename);
	
	GLuint GetAPIHandle() const { return m_hProgram;  }

private:
	GLuint m_hProgram;
};

// ----------------------------------------------------------------
// Class:		FGpuProgramContext_OpenGL
// Description: OpenGL program context
// ----------------------------------------------------------------
class FGpuProgramContext_OpenGL : public FFileSystemWalker
{
public:
	struct LProgramContent
	{
		FString m_HeaderSource;
		FString m_VertexSource;
		FString m_GeometrySource;
		FString m_FragmentSource;
		FArray<FString> m_Flags;
		FPropertyMap<FStringKey> m_Outputs;
		FPropertyMap<FStringKey> m_Samplers;
	};

	FGpuProgramContext_OpenGL();
	~FGpuProgramContext_OpenGL();

	void Initialize(FGpuContext* pDrv);

	void LoadPrograms(const FString& Path);
	void ReloadPrograms();
	void UnloadPrograms();

	FGpuProgram_OpenGL* GetProgram(uint32 ProgramHash, uint32 Combination);

private:
	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name);
	bool LoadProgram(const FPath& Filename);
	void DeletePrograms();
	bool ResolveIncludes(const FString& Filename, FString& rSource);
	FGpuProgram_OpenGL* CompileCombination(const LProgramContent&, uint32 Combination);

private:
	FMap<uint64, FGpuProgram_OpenGL*> m_Programs;
	FArray<FString> m_Filenames;

	FString m_VertexProgramTempSource;
	FString m_GeometryProgramTempSource;
	FString m_FragmentProgramTempSource;

	bint m_bFeatureHardwarePCF;
};
