ImportTarget("target_common.lua")

function Target.Execute()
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
	local winsdk_format = "%%ProgramFiles(x86)%%/Windows Kits/10/%s/10.0.18362.0/"
	local winsdk_lib_path = string.format(winsdk_format, "Lib")
	local winsdk_include_path = string.format(winsdk_format, "Include")

	rawset(target.settings, "target_64bit", true)
	target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
	target.settings.link.libpath:Add(PathJoin(msvc_path, "lib/x64"))
	target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "um/x64"))
	target.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "ucrt/x64"))

	target.settings.cc.includes:Add(PathJoin(msvc_path, "include"))
	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "um"))
	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "ucrt"))
	target.settings.cc.includes:Add(PathJoin(winsdk_include_path, "shared"))

	local msvc_path_bin = PathJoin(msvc_path, "bin/HostX64/x64/")
	target.settings.lib.exe = Stringify(PathJoin(msvc_path_bin, "lib"))
	target.settings.link.exe = Stringify(PathJoin(msvc_path_bin, "link"))
	target.settings.cc.exe_c = Stringify(PathJoin(msvc_path_bin, "cl"))
	target.settings.cc.exe_cxx = Stringify(PathJoin(msvc_path_bin, "cl"))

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