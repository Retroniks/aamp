ImportTarget("target_common.lua")

function Target.Execute()
	-- Platform specific settings
	if platform == "freebsd" then
		target.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_FREEBSD=1")
		target.settings.cc.includes:Add("/usr/local/include/")
		target.settings.link.libpath:Add("/usr/local/lib/")
	elseif platform == "linux" then
		target.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_LINUX=1")
	end

	-- Architecture specific settings
	target.settings.cc.flags:Add("-march=x86-64-v3")

	if arch == "amd64" then
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_SIMD_SSE=4")
		target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		target.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")
	else
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_SIMD_SSE=4")
		target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
	end
end	