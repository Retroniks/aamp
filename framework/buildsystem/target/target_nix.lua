Target:AddDriver("../../graphics/gpu", "../../driver/gpu_sdl")
Target:AddDriver("../../graphics/gpu", "../../driver/gpu_opengl")
Target:AddDriver("../../graphics/gpu", "../../driver/gpu_vulkan")
Target:AddDriver("../../graphics/gpu", "../../driver/gpu_stub")

BuildSystem:AddOption("compiler:clang")		-- Use Clang compiler
BuildSystem:AddOption("compiler:gcc")		-- Use GCC compiler

if arch == "amd64" then
	BuildSystem:AddOption("arch:sse4")		-- Target SSE4
	BuildSystem:AddOption("arch:avx")		-- Target AVX
	BuildSystem:AddOption("arch:avx2")		-- Target AVX2
	BuildSystem:AddOption("arch:avx512")	-- Target AVX512
end

-- -----------------------------------------------------------------
-- Function:	SetCompilerClangLocal
-- Description: N/A
-- -----------------------------------------------------------------
local function SetCompilerClangLocal(settings)
	print("buildsystem: using compiler 'clang'")

	SetCompilerClang(settings)

	settings.cc.defines:Add("F_COMPILER_CLANG=1")
end

-- -----------------------------------------------------------------
-- Function:	SetCompilerGCCLocal
-- Description: N/A
-- -----------------------------------------------------------------
local function SetCompilerGCCLocal(settings)
	print("buildsystem: using compiler 'gcc'")

	SetCompilerGCC(settings)

	settings.cc.defines:Add("F_COMPILER_GCC=1")
end

-- -----------------------------------------------------------------
-- Function:	Target:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Target:Execute()
	-- Platform specific settings
	if platform == "freebsd" then
		self.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		self.settings.cc.defines:Add("F_PLATFORM_FREEBSD=1")
		self.settings.cc.includes:Add("/usr/local/include/")
		self.settings.link.libpath:Add("/usr/local/lib/")
	elseif platform == "linux" then
		self.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		self.settings.cc.defines:Add("F_PLATFORM_LINUX=1")
	end

	-- Architecture (SSE4 minumum)
	if arch == "amd64" then
		self.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		self.settings.cc.defines:Add("F_CPU_SIMD_SSE=1")
		self.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		self.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		self.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")

		if self:HasOption("arch:avx512") then
			self.settings.cc.flags:Add("-march=x86-64-v4")
		elseif self:HasOption("arch:avx2") then
			self.settings.cc.flags:Add("-march=x86-64-v3")
		elseif self:HasOption("arch:avx") then
			self.settings.cc.flags:Add("-march=x86-64-v2")
			self.settings.cc.flags:Add("-mavx")
		elseif self:HasOption("arch:sse4") then
			self.settings.cc.flags:Add("-march=x86-64-v2")
		else
			self.settings.cc.flags:Add("-march=x86-64-v3") -- AVX2 is default
		end
	elseif arch == "arm64" then
		self.settings.cc.defines:Add("F_CPU_ARCH_ARM=1")
		self.settings.cc.defines:Add("F_CPU_SIMD_NEON=1")
		self.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		self.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		self.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")
		self.settings.cc.flags:Add("-march=native") -- not useful for shipping but works in development
	else
		error("unsupported architecture '" .. arch .. "'")
	end

	-- Compiler
	if self:HasOption("compiler:clang") then
		SetCompilerClangLocal(self.settings)
	elseif self:HasOption("compiler:gcc") then
		SetCompilerGCCLocal(self.settings)
	elseif os.getenv("CC") == "clang" then
		SetCompilerClangLocal(self.settings)
	elseif os.getenv("CC") == "gcc" then
		SetCompilerGCCLocal(self.settings)
	elseif platform == "linux" then
		SetCompilerGCCLocal(self.settings)
	else
		SetCompilerClangLocal(self.settings)
	end
end
