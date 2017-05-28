ImportTarget("target_common.lua")

local function Stringify(x)
	return '"' .. x .. '"'
end

function ExecuteWindowsTarget(target, amd64)
	SetDriversCLMod(target.settings)

	local systemroot = os.getenv("SystemRoot")
	local vscomntools = os.getenv("VS140COMNTOOLS")
	local modified_path = string.format("PATH=%s/System32/;%s/SysWow64;%s../../VC/bin/;%s../ide;%sbin;%s;%s../../;", systemroot, systemroot, vscomntools, vscomntools, vscomntools, vscomntools, vscomntools);
	ModifyEnv(modified_path)

	local vcpath = "%VS140COMNTOOLS%/../../vc/"
	local toolchain = vcpath

	if amd64 then
		toolchain = toolchain .. "bin/x86_amd64/"
		rawset(target.settings, "target_64bit", true)
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		target.settings.link.libpath:Add(vcpath .. "lib/amd64")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/8.1/Lib/winv6.3/um/x64")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/10/Lib/10.0.15063.0/ucrt/x64")
	else
		toolchain = toolchain .. "bin/"
		rawset(target.settings, "target_64bit", false)
		target.settings.config_ext = "32"
		target.settings.cc.flags:Add("/arch:SSE2")	-- SSE required for fast int-float conversions
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
		target.settings.link.libpath:Add(vcpath .. "lib")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/8.1/Lib/winv6.3/um/x86")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/10/Lib/10.0.15063.0/ucrt/x86")
	end

	target.settings.cc.exe_c	= Stringify( toolchain .. "cl" )
	target.settings.cc.exe_cxx	= Stringify( toolchain .. "cl" )
	target.settings.link.exe 	= Stringify( toolchain .. "link" )
	target.settings.lib.exe 	= Stringify( toolchain .. "lib" )

	target.settings.link.libs:Add("user32")
	target.settings.link.libs:Add("dbghelp")

	target.settings.cc.defines:Add("F_COMPILER_CL=1")
	target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS=1")
	target.settings.cc.defines:Add("_HAS_ITERATOR_DEBUGGING=0")

	target.settings.cc.flags:Add("/wd4018")			-- disable "signed/unsigned mismatch"
	target.settings.cc.flags:Add("/wd4091")			-- disable "'typedef ': ignored on left of '' when no variable is declared" (VS2015)
	target.settings.cc.flags:Add("/wd4530")			-- disable "C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc"
	target.settings.cc.flags:Add("/wd4577")			-- disable "'noexcept' used with no exception handling mode specified; termination on exception is not guaranteed. Specify /EHsc" (VS2015)
	target.settings.cc.flags:Add("/wd6255")			-- disable "_alloca indicates failure by raising a stack overflow exception.  Consider using _malloca instead."
	target.settings.cc.flags:Add("/wd28251")		-- disable "Inconsistent annotation for 'new[]': this instance has no annotations."
	target.settings.cc.flags:Add("/wd28252")		-- disable "Inconsistent annotation for 'strcpy'"
	target.settings.cc.flags:Add("/wd28253")		-- disable "Inconsistent annotation for 'strcpy'"
	target.settings.lib.flags:Add("/ignore:4221")	-- disable "no public symbols found"
end
