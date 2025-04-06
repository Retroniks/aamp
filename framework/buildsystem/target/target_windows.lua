ImportTarget("target_common.lua")

function Target.Execute()
	local function Stringify(x)
		return '"' .. x .. '"'
	end

	SetDriversCLMod(target.settings)

	-- System paths
	local program_files_path = PathUtil.ToForwardSlash(os.getenv("ProgramFiles"))
	local program_files_x86_path = PathUtil.ToForwardSlash(os.getenv("ProgramFiles(x86)"))

	-- Visual Studio base path
	local msvc_path = PathJoin(program_files_path, "Microsoft Visual Studio/2022/")

	-- Figure out which edition of Visual Studio is installed and append to path
	msvc_path = PathJoin(msvc_path, io.popen('dir "' .. msvc_path .. '" /b /ad'):lines()())

	-- Figure out installed tools version and append to path
	msvc_path = PathJoin(msvc_path, "VC/Tools/MSVC")
	msvc_path = PathJoin(msvc_path, io.popen('dir "' .. msvc_path .. '" /b /ad'):lines()())
	msvc_path = msvc_path .. "/"

	-- Windows SDK paths
	local winsdk_path = PathJoin(program_files_x86_path, "Windows Kits/10/")
	local winsdk_lib_path = PathJoin(winsdk_path, "Lib")
	local winsdk_include_path = PathJoin(winsdk_path, "Include")

	-- Figure out Windows SDK version
	local winsdk_version = io.popen('dir "' .. winsdk_lib_path .. '" /b /ad'):lines()()
	winsdk_lib_path = PathJoin(winsdk_lib_path, winsdk_version)
	winsdk_include_path = PathJoin(winsdk_include_path, winsdk_version)

	rawset(target.settings, "target_64bit", true)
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

	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS=1")
	target.settings.cc.defines:Add("F_COMPILER_CL=1")
	target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")

	-- Disable exceptions in standard library
	target.settings.cc.defines:Add("_HAS_EXCEPTIONS=0")

	-- SSE4 is minimum requirement
	target.settings.cc.defines:Add("F_CPU_SIMD_SSE=4")
	target.settings.cc.defines:Add("__SSE__")
	target.settings.cc.defines:Add("__SSE2__")
	target.settings.cc.defines:Add("__SSE3__")
	target.settings.cc.defines:Add("__SSE4_2__")
	target.settings.cc.defines:Add("__SSE4_1__")
	target.settings.cc.defines:Add("__SSE4_2__")
end