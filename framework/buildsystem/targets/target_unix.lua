ImportTarget("target_common.lua")

function Target.Execute()
	use_clang = true

	-- common settings
	target.settings.cc.flags_cxx:Add("-std=c++11")
	target.settings.cc.flags_cxx:Add("-fno-exceptions")
	target.settings.cc.flags:Add("-Werror")
	target.settings.cc.flags:Add("-Wall")

	-- compiler specific settings
	if use_clang then
		SetDriversClangMod(target.settings)

		target.settings.cc.defines:Add("F_COMPILER_CLANG=1")
	 	target.settings.cc.flags:Add("-Wno-switch")
		target.settings.cc.flags:Add("-Wno-logical-op-parentheses")
	else
		SetDriversGCCMod(target.settings)

		target.settings.cc.defines:Add("F_COMPILER_GCC=1")
		target.settings.cc.flags:Add("-Wno-parentheses");
	end

	-- platform specific settings
	if platform == "linux" then
		target.settings.cc.defines:Add("F_PLATFORM_UNIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_LINUX=1")
	elseif platform == "freebsd" then
		target.settings.cc.defines:Add("F_PLATFORM_UNIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_FREEBSD=1")
		target.settings.cc.includes:Add("/usr/local/include/")
		target.settings.link.libpath:Add("/usr/local/lib/")
	end

	-- architecture specific settings
	if arch == "amd64" then
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		target.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")
	else
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
	end
end