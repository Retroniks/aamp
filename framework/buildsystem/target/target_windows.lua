ImportTarget("target_common.lua")

-- -----------------------------------------------------------------
-- Function:	ExecuteWindowsTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ExecuteWindowsTarget(x64)
	local function Stringify(x)
		return '"' .. x .. '"'
	end

	SetDriversCLMod(target.settings)

	-- Visual Studio base path
	local msvc_path = "%ProgramFiles(x86)%/Microsoft Visual Studio/2019/"

	-- Figure out which edition of Visual Studio is installed and append to path
	msvc_path = PathJoin(msvc_path, io.popen('dir "' .. msvc_path .. '" /b /ad'):lines()())

	-- Figure out installed tools version and append to path
	msvc_path = PathJoin(msvc_path, "VC/Tools/MSVC")
	msvc_path = PathJoin(msvc_path, io.popen('dir "' .. msvc_path .. '" /b /ad'):lines()())
	msvc_path = msvc_path .. "/"

	-- Windows SDK paths
	local winsdk_format = "%%ProgramFiles(x86)%%/Windows Kits/10/%s/10.0.17763.0/"
	local winsdk_lib_path = string.format(winsdk_format, "Lib")
	local winsdk_include_path = string.format(winsdk_format, "Include")

	if x64 then
		rawset(target.settings, "target_64bit", true)
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
		target.settings.link.libpath:Add(msvc_path .. "lib/x64")
		target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "um/x64"))
		target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "ucrt/x64"))
		msvc_path = PathJoin(msvc_path, "bin/HostX64/x64/")
	else
		rawset(target.settings, "target_64bit", false)
		target.settings.config_ext = "32"
		target.settings.cc.flags:Add("/arch:SSE2")	-- SSE required for fast int-float conversions
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
		target.settings.link.libpath:Add(msvc_path .. "lib/x86")
		target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "um/x86"))
		target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "ucrt/x86"))
		msvc_path = PathJoin(msvc_path, "bin/HostX86/x86/")
	end

	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "um"))
	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "ucrt"))
	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "shared"))

	target.settings.lib.exe = Stringify(PathJoin(msvc_path, "lib"))
	target.settings.link.exe = Stringify(PathJoin(msvc_path, "link"))
	target.settings.cc.exe_c = Stringify(PathJoin(msvc_path, "cl"))
	target.settings.cc.exe_cxx = Stringify(PathJoin(msvc_path, "cl"))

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