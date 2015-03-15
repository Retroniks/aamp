function Target.Execute()
	clang = true

	if clang then
		SetDriversClangMod(target.settings)
	else
		SetDriversGCCMod(target.settings)

		target.settings.cc.flags:Add("-Wno-parentheses");
	end

	target.settings.cc.includes:Add("/usr/local/include/")
	target.settings.link.libpath:Add("/usr/local/lib/")

	-- flags
	target.settings.cc.flags_cxx:Add("-std=c++11")
	target.settings.cc.flags_cxx:Add("-fno-exceptions")
	target.settings.cc.flags:Add("-Werror")
	--target.settings.cc.flags:Add("-Wfatal-errors")
	target.settings.cc.flags:Add("-Wall")
	
	if clang then
	 	target.settings.cc.flags:Add("-Wno-switch")
		target.settings.cc.flags:Add("-Wno-logical-op-parentheses")
	end

	--defines
	target.settings.cc.defines:Add("F_PLATFORM_LINUX=1")
	target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	target.settings.cc.defines:Add("F_CPU_ARCH_X86_64=1")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")

	if clang then
		target.settings.cc.defines:Add("F_COMPILER_CLANG=1")
	else
		target.settings.cc.defines:Add("F_COMPILER_GCC=1")
	end

	if arch == "amd64" then
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		target.settings.cc.defines:Add("_FILE_OFFSET_BITS=64")
	else
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
	end
end