// ----------------------------------------------------------------
// File: gpu_shadercompiler.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/delegate.h>
#include <framework/graphics/gpu/gpu_shader.h>

class FString;

// ----------------------------------------------------------------
// Class:		FGpuShaderCompiler
// Description:	N/A
// ----------------------------------------------------------------
class FGpuShaderCompiler
{
public:
	using LDependencyCallback = FDelegate<bool(const FString&)>;

	FGpuShaderCompiler();
	~FGpuShaderCompiler() = default;

	// Load shader source from file, optionally collecting paths and invoking a callback before each dependency read
	bool LoadSource(const FString& Filename, FGpuShaderSource& rShaderSource, FArray<FString>* pOutDependencies = nullptr, const LDependencyCallback* pDependencyCallback = nullptr);
	// Compile shader source to binary
	bool CompileSource(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats, FGpuShaderBinary& rShaderBinary);
	// Compile all shaders matching a pattern in a directory
	bool CompileDirectory(const FString& Path, const FString& Pattern, const FArray<FGpuShaderFormat>& Formats, FArray<FGpuShaderBinary>& rShaderBinaries);
	// Returns the global shader version, bump to recompile
	static constexpr uint32 GetVersion() { return 1; }

private:
	// Resolve #include directives, optionally collecting paths and invoking a callback before each dependency read
	bool ResolveIncludes(const FString& Filename, FString& rSource, FArray<FString>* pDependencies, const LDependencyCallback* pDependencyCallback);
	// Get flag defines string
	FString GetFlagDefinesString(const FGpuShaderSource& Source, int Combination);

	// Compile all non-SDL formats
	bool CompileNativeFormats(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats, FGpuShaderBinary& rBinary);
	// Generate the SDL format while retaining the precompiled native formats
	bool CompileSDLFormat(const FGpuShaderSource& Source, const FArray<FGpuShaderFormat>& Formats, const FArray<FGpuShaderFormat>& NativeFormats, FGpuShaderBinary& rNativeBinary, FGpuShaderBinary& rBinary);

	// Compile GLSL shader source to GLSL to use with OpenGL (not SPIR-V)
	bool CompileShaderSource_GLSL_OpenGL(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary);
	// Compile GLSL shader source to SPIR-V binary, the SDL target packs storage buffers using the native reflection
	bool CompileShaderSource_GLSL_Vulkan(const FGpuShaderSource& Source, int Combination, FGpuShaderBinary& rBinary, FGpuShaderFormat Format, const FGpuShaderIR* pNativeIR = nullptr);

private:
	FString m_HeaderOpenGL;
	FString m_HeaderVulkan;
	FString m_HeaderVulkanSDL;
};
