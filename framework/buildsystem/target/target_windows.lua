if arch == "amd64" then
	BuildSystem:AddOption("arch:sse4")		-- Target SSE4
	BuildSystem:AddOption("arch:avx")		-- Target AVX
	BuildSystem:AddOption("arch:avx2")		-- Target AVX2
	BuildSystem:AddOption("arch:avx512")	-- Target AVX512
end

-- -----------------------------------------------------------------
-- Function:	GetVisualStudioPath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetVisualStudioPath(program_files_path, supported_versions)
	-- Find the first installed version of Visual Studio given the argument
	for _, version in ipairs(supported_versions) do
		local msvc_path = PathJoin(program_files_path, PathJoin("Microsoft Visual Studio", version))

		-- Figure out which edition of Visual Studio is installed and append to path
		-- Suppress "File Not Found" output by redirecting stderr to nul
		local edition = io.popen('dir "' .. msvc_path .. '" /b /ad 2>nul'):lines()()
		if edition ~= nil and edition ~= "File Not Found" then
			msvc_path = PathJoin(msvc_path, edition)

			-- Figure out installed tools version and append to path
			msvc_path = PathJoin(msvc_path, "VC/Tools/MSVC")
			msvc_path = PathJoin(msvc_path, io.popen('dir "' .. msvc_path .. '" /b /ad'):lines()())
			msvc_path = msvc_path .. "/"

			return msvc_path
		end
	end

	error("buildsystem: No supported version of Visual Studio found (" .. table.concat(supported_versions, ", ") .. ")")
end

-- -----------------------------------------------------------------
-- Function:	Target:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Target:Execute()
	SetCompilerCL(self.settings)

	-- System paths
	local program_files_path = PathUtil.ToPOSIX(os.getenv("ProgramFiles"))
	local program_files_x86_path = PathUtil.ToPOSIX(os.getenv("ProgramFiles(x86)"))

	-- Visual Studio path
	local supported_msvc_versions = { "18", "2022" }
	local msvc_path = GetVisualStudioPath(program_files_path, supported_msvc_versions)

	-- Windows SDK paths
	local winsdk_path = PathJoin(program_files_x86_path, "Windows Kits/10/")
	local winsdk_lib_path = PathJoin(winsdk_path, "Lib")
	local winsdk_include_path = PathJoin(winsdk_path, "Include")

	-- Figure out Windows SDK version
	local winsdk_version = io.popen('dir "' .. winsdk_lib_path .. '" /b /ad'):lines()()
	winsdk_lib_path = PathJoin(winsdk_lib_path, winsdk_version)
	winsdk_include_path = PathJoin(winsdk_include_path, winsdk_version)

	self.settings.link.libpath:Add(PathJoin(msvc_path, "lib/x64"))
	self.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "um/x64"))
	self.settings.link.libpath:Add(PathJoin(winsdk_lib_path, "ucrt/x64"))

	self.settings.cc.includes:Add(PathJoin(msvc_path, "include"))
	self.settings.cc.includes:Add(PathJoin(winsdk_include_path, "um"))
	self.settings.cc.includes:Add(PathJoin(winsdk_include_path, "ucrt"))
	self.settings.cc.includes:Add(PathJoin(winsdk_include_path, "shared"))

	local msvc_path_bin = PathJoin(msvc_path, "bin/HostX64/x64/")
	self.settings.lib.exe = ToQuotedString(PathJoin(msvc_path_bin, "lib.exe"))
	self.settings.link.exe = ToQuotedString(PathJoin(msvc_path_bin, "link.exe"))
	self.settings.cc.exe_c = ToQuotedString(PathJoin(msvc_path_bin, "cl.exe"))
	self.settings.cc.exe_cxx = ToQuotedString(PathJoin(msvc_path_bin, "cl.exe"))

	self.settings.link.libs:Add("user32")
	self.settings.link.libs:Add("dbghelp")

	self.settings.cc.defines:Add("F_PLATFORM_WINDOWS=1")
	self.settings.cc.defines:Add("F_COMPILER_CL=1")
	self.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	self.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	self.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")

	-- Disable exceptions in standard library
	self.settings.cc.defines:Add("_HAS_EXCEPTIONS=0")

	-- Architecture (SSE4 minumum)
	self.settings.cc.defines:Add("F_CPU_SIMD_SSE")
	self.settings.cc.defines:Add("__SSE__")
	self.settings.cc.defines:Add("__SSE2__")
	self.settings.cc.defines:Add("__SSE3__")
	self.settings.cc.defines:Add("__SSE4_2__")
	self.settings.cc.defines:Add("__SSE4_1__")
	self.settings.cc.defines:Add("__SSE4_2__")

	if BuildSystem:HasOption("arch:avx512") then
		self.settings.cc.flags:Add("/arch:AVX512")
	elseif BuildSystem:HasOption("arch:avx2") then
		self.settings.cc.flags:Add("/arch:AVX2")
	elseif BuildSystem:HasOption("arch:avx") then
		self.settings.cc.flags:Add("/arch:AVX")
	elseif BuildSystem:HasOption("arch:sse4") then 
		self.settings.cc.flags:Add("/arch:SSE2")
	else
		self.settings.cc.flags:Add("/arch:AVX2") -- AVX2 is default
	end
end