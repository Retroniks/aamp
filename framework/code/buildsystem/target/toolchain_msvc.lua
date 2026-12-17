local supported_msvc_versions = { "18", "2022" }
local supported_msvc_editions = { "Enterprise", "Professional", "Community", "BuildTools" }

BuildSystem:AddOption("compiler:clang-cl")	-- Use clang-cl compiler instead of cl

if arch == "amd64" then
	BuildSystem:AddOption("arch:sse4")		-- Target SSE4
	BuildSystem:AddOption("arch:avx")		-- Target AVX
	BuildSystem:AddOption("arch:avx2")		-- Target AVX2
	BuildSystem:AddOption("arch:avx512")	-- Target AVX512
end

-- -----------------------------------------------------------------
-- Function:	ScanRCDependencies
-- Description:	.rc file dependency scanner
-- -----------------------------------------------------------------
local function ScanRCDependencies(rc_path)
	local rc_dir = PathDir(rc_path)
	local file = io.open(rc_path, "r")
	if not file then
		return {}
	end

	local deps = {}
	for line in file:lines() do
		local stripped = line:match("^%s*(.-)%s*$")
		local include_path = stripped:match('^#%s*include%s+"([^"]+)"')
		if include_path then
			table.insert(deps, PathJoin(rc_dir, include_path))
		elseif not stripped:match("^//") and not stripped:match("^#") and not stripped:match("^VALUE%s") then
			for path in stripped:gmatch('"([^"]+%.[^"]+)"') do
				table.insert(deps, PathJoin(rc_dir, path))
			end
		end
	end

	file:close()

	return deps
end

-- -----------------------------------------------------------------
-- Function:	GetWindowsSDK
-- Description: N/A
-- -----------------------------------------------------------------
local function GetWindowsSDK(program_files_x86_path)
	if cached_windows_sdk then
		return cached_windows_sdk
	end

	local winsdk_path = PathJoin(program_files_x86_path, "Windows Kits/10/")
	local winsdk_lib_path = PathJoin(winsdk_path, "Lib")
	local winsdk_include_path = PathJoin(winsdk_path, "Include")

	-- Pick latests installed Windows SDK version
	local winsdk_version = nil
	local handle = io.popen('dir "' .. winsdk_lib_path .. '" /b /ad')
	for version in handle:lines() do
		if winsdk_version == nil or version > winsdk_version then
			winsdk_version = version
		end
	end
	handle:close()

	if winsdk_version == nil then
		error("buildsystem: no Windows SDK found at '" .. winsdk_lib_path .. "'")
	end

	print("buildsystem: using Windows SDK " .. winsdk_version)

	cached_windows_sdk = {
		version = winsdk_version,
		bin_path = PathJoin(PathJoin(winsdk_path, "bin"), winsdk_version .. "/x64"),
		lib_path = PathJoin(winsdk_lib_path, winsdk_version),
		include_path = PathJoin(winsdk_include_path, winsdk_version)
	}
	return cached_windows_sdk
end

-- -----------------------------------------------------------------
-- Function:	GetVisualStudioPath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetVisualStudioPath(program_files_path, supported_versions, supported_editions)
	if cached_vs_path then
		return cached_vs_path
	end

	-- Find the first installed version of Visual Studio given the priority order
	for _, version in ipairs(supported_versions) do
		local msvc_path = PathJoin(program_files_path, PathJoin("Microsoft Visual Studio", version))

		for _, edition in ipairs(supported_editions) do
			local edition_path = PathJoin(msvc_path, edition)
			local handle = io.popen('dir "' .. edition_path .. '" /b /ad 2>nul')
			local exists = handle:read("*a")
			handle:close()
			if exists ~= nil and exists ~= "" then
				print("buildsystem: using Visual Studio " .. version .. " (" .. edition .. ")")
				cached_vs_path = edition_path
				return cached_vs_path
			end
		end
	end

	error("buildsystem: no supported version of Visual Studio found (" .. table.concat(supported_versions, ", ") .. ")")
end

-- -----------------------------------------------------------------
-- Function:	GetMSVCToolchainPath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetMSVCToolchainPath(msvc_path)
	if cached_msvc_toolchain_path then
		return cached_msvc_toolchain_path
	end

	-- Pick the latest installed MSVC toolchain version
	local toolchain_path = PathJoin(msvc_path, "VC/Tools/MSVC")
	local latest_version = nil
	local handle = io.popen('dir "' .. toolchain_path .. '" /b /ad')
	for version in handle:lines() do
		if latest_version == nil or version > latest_version then
			latest_version = version
		end
	end
	handle:close()

	if latest_version == nil then
		error("buildsystem: no MSVC toolchain found at '" .. toolchain_path .. "'")
	end

	print("buildsystem: using MSVC toolchain " .. latest_version)

	cached_msvc_toolchain_path = PathJoin(toolchain_path, latest_version) .. "/"
	return cached_msvc_toolchain_path
end

-- -----------------------------------------------------------------
-- Function:	GetLLVMToolchainPath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetLLVMToolchainPath(msvc_path)
	local toolchain_path = PathJoin(msvc_path, "VC/Tools/LLVM")
	return toolchain_path
end

-- -----------------------------------------------------------------
-- Function:	GetLLVMRuntimePath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetLLVMRuntimePath(llvm_toolchain_path)
	if cached_llvm_runtime_path then
		return cached_llvm_runtime_path
	end

	-- Pick the latest installed clang version compared as numbers
	local clang_path = PathJoin(llvm_toolchain_path, "x64/lib/clang")
	local latest_version = nil
	local handle = io.popen('dir "' .. PathUtil.ToWindows(clang_path) .. '" /b /ad 2>nul')
	for version in handle:lines() do
		local number = tonumber(version:match("^(%d+)"))
		if number ~= nil and (latest_version == nil or number > tonumber(latest_version:match("^(%d+)"))) then
			latest_version = version
		end
	end
	handle:close()

	if latest_version == nil then
		error("buildsystem: no clang runtime found at '" .. clang_path .. "'")
	end

	cached_llvm_runtime_path = PathJoin(clang_path, latest_version .. "/lib/windows/")
	return cached_llvm_runtime_path
end

-- -----------------------------------------------------------------
-- Function:	Target:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Target:Execute()
	local use_clang = self:HasOption("compiler:clang-cl")

	-- Compiler setup
	if use_clang then
		SetCompilerClangCL(self.settings)
	else
		SetCompilerCL(self.settings)
	end

	-- System paths
	local program_files_path = PathUtil.ToPOSIX(os.getenv("ProgramFiles"))
	local program_files_x86_path = PathUtil.ToPOSIX(os.getenv("ProgramFiles(x86)"))

	-- Windows SDK
	local winsdk = GetWindowsSDK(program_files_x86_path)

	-- Default includes and libs
	self.settings.cc.includes:Add(PathJoin(winsdk.include_path, "um"))
	self.settings.cc.includes:Add(PathJoin(winsdk.include_path, "ucrt"))
	self.settings.cc.includes:Add(PathJoin(winsdk.include_path, "shared"))

	self.settings.link.libpath:Add(PathJoin(winsdk.lib_path, "um/x64"))
	self.settings.link.libpath:Add(PathJoin(winsdk.lib_path, "ucrt/x64"))
	self.settings.link.libs:Add("dbghelp")

	-- Setup toolchain
	local msvc_path = GetVisualStudioPath(program_files_path, supported_msvc_versions, supported_msvc_editions)
	local debugger_envs = {}

	if use_clang then
		local llvm_toolchain_path = GetLLVMToolchainPath(msvc_path)
		local llvm_toolchain_bin_path = PathJoin(llvm_toolchain_path, "x64/bin/")

		self.settings.cc.exe_c = ToQuotedString(PathJoin(llvm_toolchain_bin_path, "clang-cl.exe"))
		self.settings.cc.exe_cxx = ToQuotedString(PathJoin(llvm_toolchain_bin_path, "clang-cl.exe"))
		self.settings.lib.exe = ToQuotedString(PathJoin(llvm_toolchain_bin_path, "llvm-lib.exe"))
		self.settings.link.exe = ToQuotedString(PathJoin(llvm_toolchain_bin_path, "lld-link.exe"))

		table.insert(debugger_envs, GetLLVMRuntimePath(llvm_toolchain_path))
	else
		local msvc_toolchain_path = GetMSVCToolchainPath(msvc_path)
		local msvc_toolchain_bin_path = PathJoin(msvc_toolchain_path, "bin/HostX64/x64/")

		self.settings.cc.exe_c = ToQuotedString(PathJoin(msvc_toolchain_bin_path, "cl.exe"))
		self.settings.cc.exe_cxx = ToQuotedString(PathJoin(msvc_toolchain_bin_path, "cl.exe"))
		self.settings.lib.exe = ToQuotedString(PathJoin(msvc_toolchain_bin_path, "lib.exe"))
		self.settings.link.exe = ToQuotedString(PathJoin(msvc_toolchain_bin_path, "link.exe"))

		self.settings.cc.includes:Add(PathJoin(msvc_toolchain_path, "include/"))
		self.settings.link.libpath:Add(PathJoin(msvc_toolchain_path, "lib/x64/"))

		table.insert(debugger_envs, msvc_toolchain_bin_path)
	end

	rawset(self.settings, "debugger_envs", debugger_envs)

	-- Resource compiler setup
	local rc_exe = ToQuotedString(PathJoin(winsdk.bin_path, "rc.exe"))
	rawset(self.settings, "RC", function(settings, rc_file)
		local res_path = PathBase(settings.cc.Output(settings, rc_file)) .. ".res"
		local command_line = string.format("%s /nologo /fo %s /i %s %s", 
			rc_exe, 
			PathUtil.ToWindows(res_path), 
			PathUtil.ToWindows(PathDir(rc_file)), 
			PathUtil.ToWindows(rc_file)
		)

		AddJob(res_path, "rc " .. rc_file, command_line)
		AddDependency(res_path, rc_file)
	
		for _, dep in ipairs(ScanRCDependencies(rc_file)) do
			AddDependency(res_path, dep)
		end

		settings.link.extrafiles:Add(res_path)
	end)

	-- Defines
	self.settings.cc.defines:Add("F_PLATFORM_WINDOWS=1")
	self.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
	self.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	self.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")

	-- Architecture (SSE4 minumum)
	self.settings.cc.defines:Add("F_CPU_SIMD_SSE")

	-- AVX2 is default unless a lower arch is picked
	local has_avx2 = self:HasOption("arch:avx512") or self:HasOption("arch:avx2") or not (self:HasOption("arch:avx") or self:HasOption("arch:sse4"))
	local has_avx = has_avx2 or self:HasOption("arch:avx")
	if has_avx then
		self.settings.cc.defines:Add("F_CPU_SIMD_AVX=1")
	end
	if has_avx2 then
		self.settings.cc.defines:Add("F_CPU_SIMD_AVX2=1")
	end

	if use_clang then
		-- Identical to toolchain_nix
		if self:HasOption("arch:avx512") then
			self.settings.cc.flags:Add("-march=x86-64-v4")
		elseif self:HasOption("arch:avx2") then
			self.settings.cc.flags:Add("-march=x86-64-v3")
		elseif self:HasOption("arch:avx") then
			self.settings.cc.flags:Add("-march=x86-64-v2")
			self.settings.cc.flags:Add("-mavx")
		elseif self:HasOption("arch:sse4") then
			self.settings.cc.flags:Add("-march=x86-64-v2")
		else
			self.settings.cc.flags:Add("-march=x86-64-v3") -- AVX2 is default
		end
	else
		self.settings.cc.defines:Add("__SSE__")
		self.settings.cc.defines:Add("__SSE2__")
		self.settings.cc.defines:Add("__SSE3__")
		self.settings.cc.defines:Add("__SSE4_1__")
		self.settings.cc.defines:Add("__SSE4_2__")

		if self:HasOption("arch:avx512") then
			self.settings.cc.flags:Add("/arch:AVX512")
		elseif self:HasOption("arch:avx2") then
			self.settings.cc.flags:Add("/arch:AVX2")
		elseif self:HasOption("arch:avx") then
			self.settings.cc.flags:Add("/arch:AVX")
		elseif self:HasOption("arch:sse4") then
			self.settings.cc.flags:Add("/arch:SSE2")
		else
			self.settings.cc.flags:Add("/arch:AVX2") -- AVX2 is default
		end
	end
end
