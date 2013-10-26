function Target.Execute()
	clang = false

	if clang then
		SetDriversClang(target.settings)
	else
		SetDriversGCC(target.settings)
	end

	target.settings.cc.flags_cxx:Add("-std=c++0x")
	target.settings.cc.flags_cxx:Add("-fno-exceptions")
	target.settings.cc.flags:Add("-Wfatal-errors")
	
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

	-- flags
	if clang then
	 	target.settings.cc.flags:Add("-Wno-switch")
		target.settings.cc.flags:Add("-Wno-logical-op-parentheses")
	end

	-- libs
	target.settings.link.libs:Add("pthread")
	target.settings.link.libs:Add("X11")
end