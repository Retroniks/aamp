ImportTarget("target_common.lua")

BuildSystem:AddOption("compiler:clang")
BuildSystem:AddOption("compiler:gcc")

local function SetupCompiler_Clang(settings)
	SetDriversClangMod(self.settings)

	self.settings.cc.defines:Add("F_COMPILER_CLANG=1")
	self.settings.cc.flags:Add("-Wno-logical-op-parentheses")
end

local function SetupCompiler_GCC(settings)
	SetDriversGCCMod(self.settings)

	self.settings.cc.defines:Add("F_COMPILER_GCC=1")
	self.settings.link.flags:Add("-lstdc++")
end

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

		if BuildSystem:HasOption("arch:avx512") then
			self.settings.cc.flags:Add("-march=x86-64-v4")
		elseif BuildSystem:HasOption("arch:avx2") then
			self.settings.cc.flags:Add("-march=x86-64-v3")
		elseif BuildSystem:HasOption("arch:avx") then
			self.settings.cc.flags:Add("-march=x86-64-v2")
			self.settings.cc.flags:Add("-mavx")
		elseif BuildSystem:HasOption("arch:sse4") then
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
	if BuildSystem:HasOption("compiler:clang") then
		SetupCompiler_Clang(self.settings)
	elseif BuildSystem:HasOption("compiler:gcc") then
		SetupCompiler_GCC(self.settings)
	elseif os.getenv("CC") == "clang" then
		SetupCompiler_Clang(self.settings)
	elseif os.getenv("CC") == "gcc" then
		SetupCompiler_GCC(self.settings)
	elseif platform == "linux" then
		SetupCompiler_GCC(self.settings)
	else
		SetupCompiler_Clang(self.settings)
	end
end