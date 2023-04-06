ImportTarget("target_common.lua")

function Target.Execute()
	local compiler_arg = ScriptArgs["compiler"]
	local use_clang = true

	if compiler_arg ~= nil then
		if compiler_arg == "clang" then
			use_clang = true
		elseif compiler_arg == "gcc" then
			use_clang = false
		else
			print("buildsys: unknown compiler '" .. compiler_arg .. "', exiting")
			os.exit()
		end		
	end

	-- common settings
	target.settings.cc.flags:Add("-ansi")
	target.settings.cc.flags:Add("-Wall")
	target.settings.cc.flags:Add("-Werror")
	target.settings.cc.flags:Add("-Wno-switch");
	target.settings.cc.flags_cxx:Add("-std=c++20")
	target.settings.cc.flags_cxx:Add("-fno-exceptions")

	-- compiler specific settings
	if use_clang then
		print("buildsystem: compiling with clang")
		SetDriversClangMod(target.settings)

		target.settings.cc.defines:Add("F_COMPILER_CLANG=1")
		target.settings.cc.flags:Add("-Wno-logical-op-parentheses")
	else
		print("buildsystem: compiling with gcc")
		SetDriversGCCMod(target.settings)

		target.settings.cc.defines:Add("F_COMPILER_GCC=1")
		target.settings.cc.flags:Add("-Wno-sign-compare")
		target.settings.link.flags:Add("-lstdc++")
	end

	-- platform specific settings
	if platform == "freebsd" then
		target.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_FREEBSD=1")
		target.settings.cc.includes:Add("/usr/local/include/")
		target.settings.link.libpath:Add("/usr/local/lib/")
	elseif platform == "linux" then
		target.settings.cc.defines:Add("F_PLATFORM_NIX=1")
		target.settings.cc.defines:Add("F_PLATFORM_LINUX=1")
	end

	-- architecture specific settings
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