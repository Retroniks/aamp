ImportTarget("target_common.lua")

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
	self.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	self.settings.cc.defines:Add("F_CPU_SIMD_SSE")
	self.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	self.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
	self.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")

	if BuildSystem:CheckHint("arch:avx512") then
		self.settings.cc.flags:Add("-march=x86-64-v4")
	elseif BuildSystem:CheckHint("arch:avx2") then
		self.settings.cc.flags:Add("-march=x86-64-v3")
	elseif BuildSystem:CheckHint("arch:avx") then
		self.settings.cc.flags:Add("-march=x86-64-v2")
		self.settings.cc.flags:Add("-mavx")
	elseif BuildSystem:CheckHint("arch:sse4") then 
		self.settings.cc.flags:Add("-march=x86-64-v2")
	else
		self.settings.cc.flags:Add("-march=x86-64-v3") -- AVX2 is default
	end
end	