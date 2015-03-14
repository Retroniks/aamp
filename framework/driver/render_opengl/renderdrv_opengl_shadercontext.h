// ----------------------------------------------------------------
// File: renderdrv_opengl_shadercontext.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/file.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/stream/filesystem.h>
#include <framework/base/containers/map.h>
#include <framework/base/containers/path.h>
#include <framework/graphics/driver/renderdrv.h>

// ----------------------------------------------------------------
// Class:		FShaderContext_OpenGL
// Description: OpenGL shader context
// ----------------------------------------------------------------
class FShaderContext_OpenGL : public FFileSystemWalker
{
public:
	enum LSection
	{
		SECTION_VOID,
		SECTION_SETUP,
		SECTION_ALLPROGRAM,
		SECTION_VERTEXPROGRAM,
		SECTION_GEOMETRYPROGRAM,
		SECTION_FRAGMENTPROGRAM
	};

	struct LShaderContent
	{
		FString m_VertexProgramSource;		// #vertexprogram block
		FString m_GeometryProgramSource;	// #fragmentprogram block
		FString m_FragmentProgramSource;	// #fragmentprogram block
		FArray<FString> m_Setup;			// #setup block
	};

	struct LShader
	{
		LShader() : m_hProgram(0) { }
		~LShader() { }

		GLuint m_hProgram;
	};

	FShaderContext_OpenGL();
	~FShaderContext_OpenGL();

	void Initialize(FRenderDriver* pDrv);

	void LoadShaders(const FString& Path);
	void ReloadShaders();
	void UnloadShaders();

	LShader* GetShader(int32 Shader, int32 Variation);

private:
	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name);

	bool LoadShader(const FPath& Filename);
	void ParseShader(FInputStream&, const FPath&, LShaderContent&, LSection = SECTION_VOID);
	void ParseVariationFlags(const LShaderContent&, FArray<FString>& rVariationFlags);

	bool CompileProgram(int hProgram);
	bool CompileCombination(LShader&, const LShaderContent&, const FArray<FString>* pFlagCombination);

	void SetupShaderProgram(LShader&, const LShaderContent&);
	void DeleteShaderPrograms();

	FArray< FArrayPOD<int> > GenCombination(int n);

	uint64 GetKey(uint32 Shader, uint32 Variation) { return uint64(Shader) | (uint64(Variation)<<32); }

private:
	FMap<uint64, LShader> m_Shaders;
	FArray<FString> m_ShaderFilenames;

	bint m_bFeatureHardwarePCF;
};
