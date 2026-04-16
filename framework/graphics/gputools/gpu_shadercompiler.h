// ----------------------------------------------------------------
// File: gpu_shadercompiler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/graphics/gpu/gpu_shader.h>

class FString;

// ----------------------------------------------------------------
// Class:		FGpuShaderCompiler
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderCompiler
{
public:
	FGpuShaderCompiler();
	~FGpuShaderCompiler() = default;

	// Load shader source from file
	bool LoadSource(const FString& Filename, FGpuShaderSource& rShaderSource);
	// Compile shader source to binary
	bool CompileSource(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats, FGpuShaderBinary& rShaderBinary);
	// Compile all shaders in a directory
	bool CompileDirectory(const FString& Path, const FArray<FGpuShaderFormat>& Formats, FArray<FGpuShaderBinary>& rShaderBinaries);
	// Returns the global shader version, bump to recompile
	static constexpr uint32 GetVersion() { return 1; }

private:
	// Resolve #include directives
	bool ResolveIncludes(const FString& Filename, FString& rSource);
	// Get flag defines string
	FString GetFlagDefinesString(const FGpuShaderSource& Source, int Combination);

	// Compile GLSL shader source to GLSL to use with OpenGL (not SPIR-V)
	bool CompileShaderSource_GLSL_OpenGL(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary);
	// Compile GLSL shader source to SPIR-V binary
	bool CompileShaderSource_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary);

private:
	FString m_HeaderOpenGL;
	FString m_HeaderVulkan;
};
