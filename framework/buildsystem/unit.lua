-- -----------------------------------------------------------------
-- Function:	Using
-- Description: N/A
-- -----------------------------------------------------------------
local function Using(self, other_unit)
	local other_path = PathJoin(PathUtil.GetScriptPath(), other_unit)

	table.insert(self.dependencies, other_path)

	BuildSystem:AddUnit(other_unit, true)
end

-- -----------------------------------------------------------------
-- Function:	DefaultInit
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultInit(self)
	self.static_library = true
end

-- -----------------------------------------------------------------
-- Function:	DefaultPatch
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultPatch(self, settings, target, config)
	assert(settings and target and config)

	if self.static_library or self.shared_library then
		local libfile = settings.lib.Output(settings, self.path)

		if settings.compiler == "gcc" or settings.compiler == "clang" then
			-- convert "dir/file" to "dir/libfile.a"
			libfile = PathJoin(PathDir(libfile), "lib" .. PathFilename(libfile) .. ".a")
			settings.link.extrafiles:Add(libfile)
		else
			settings.link.libs:Add(libfile)
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultPatchLocal
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultPatchLocal(self, settings, target, config)
	assert(settings and target and config)

	if self:IsDeoptimized(config.name) then
		print("buildsystem: unit '" .. self.path .. "' is deoptimized in config '" .. config.name .. "'")
		SettingsUtil.Deoptimize(settings)
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultPatchGlobal
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultPatchGlobal(self, settings, target, config)
end

-- -----------------------------------------------------------------
-- Function:	DefaultBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultBuild(self, settings)
	assert(settings)

	-- Compile RC files
	if next(self.rc_files) and settings.RC then
		for _,rc_file in ipairs(self.rc_files) do
			settings.RC(settings, PathJoin(self.path, rc_file))
		end
	end

	-- Collect source files
	local c_src = CollectRecursive(PathJoin(self.path, "*.c"))
	local cpp_src = CollectRecursive(PathJoin(self.path, "*.cpp"))
	local output = nil

	-- Compile sources
	if next(c_src) or next(cpp_src) then
		local obj = Compile(settings, c_src, cpp_src)
		if self.static_library then
			output = StaticLibrary(settings, self.path, obj)
		elseif self.shared_library then
			output = SharedLibrary(settings, self.path, obj)
		elseif self.executable then
			output = Link(settings, self.target_name, obj)
		end

		-- Add global source dependencies
		if next(settings.source_dependencies) then
			for _,source_file in ipairs(TableFlatten(c_src)) do
				AddDependency(source_file, settings.source_dependencies)
			end
			for _,source_file in ipairs(TableFlatten(cpp_src)) do
				AddDependency(source_file, settings.source_dependencies)
			end
		end
	end

	self:PostBuild(output)
end

-- -----------------------------------------------------------------
-- Function:	DefaultPostBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultPostBuild(self, output)
	-- post copy
	if output and self.executable and next(self.post_copy) and not BuildSystem:HasOption("no-post-copy") then
		for _,post_copy in ipairs(self.post_copy) do
			local dest = PathJoin(self.post_copy_root, post_copy)
			if PathUtil.IsDirectoryPath(post_copy) then
				dest = PathJoin(dest, PathFilename(output))
			end
			self:PostCopy(output, dest)
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultPostCopy
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultPostCopy(self, source, dest)
	CopyFile(dest, source)
end

-- -----------------------------------------------------------------
-- Function:	DefaultIncludeInTarget
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultIncludeInTarget(self, target)
	return true
end

-- -----------------------------------------------------------------
-- Function:	DefaultIncludeInConfig
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultIncludeInConfig(self, config)
	return true
end

-- -----------------------------------------------------------------
-- Function:	Deoptimize
-- Description: N/A
-- -----------------------------------------------------------------
local function Deoptimize(self, config)
	self.deoptimized_configs[config] = true
end

-- -----------------------------------------------------------------
-- Function:	IsDeoptimized
-- Description: N/A
-- -----------------------------------------------------------------
local function IsDeoptimized(self, config)
	if self.deoptimized_configs ~= nil then
		return self.deoptimized_configs[config] == true
	else
		return false
	end
end

-- -----------------------------------------------------------------
-- Function:	GetAbsolutePath
-- Description: N/A
-- -----------------------------------------------------------------
local function GetAbsolutePath(self)
	-- self.path is relative to cwd
	return PathJoin(PathUtil.GetWorkingDirectory(), self.path)
end

-- -----------------------------------------------------------------
-- Function:	GetWorkingDirectory
-- Description: N/A
-- -----------------------------------------------------------------
local function GetWorkingDirectory(self)
	-- self.working_directory is relative to unit directory
	return PathJoin(self:GetAbsolutePath(), self.working_directory)
end

-- -----------------------------------------------------------------
-- Function:	NewUnit
-- Description:	Create a new unit
-- Parameters:	path - Path to unit
--				automatic - true if unit is added as a dependency
-- -----------------------------------------------------------------
function NewUnit(path, automatic)
	local unit = {
		path = path,
		automatic = automatic == true,
		target_name = "",
		executable = false,
		static_library = false,
		shared_library = false,
		working_directory = "",
		deoptimized_configs = {},
		post_copy = {},
		post_copy_root = PathUtil.GetWorkspacePathAbsolute(),
		rc_files = {},
		dependencies = {},

		Using = Using,
		Init = DefaultInit,
		DefaultInit = DefaultInit,
		Patch = DefaultPatch,
		DefaultPatch = DefaultPatch,
		PatchLocal = DefaultPatchLocal,
		DefaultPatchLocal = DefaultPatchLocal,
		PatchGlobal = DefaultPatchGlobal,
		DefaultPatchGlobal = DefaultPatchGlobal,
		Build = DefaultBuild,
		DefaultBuild = DefaultBuild,
		PostBuild = DefaultPostBuild,
		DefaultPostBuild = DefaultPostBuild,
		PostCopy = DefaultPostCopy,
		DefaultPostCopy = DefaultPostCopy,
		IncludeInTarget = DefaultIncludeInTarget,
		DefaultIncludeInTarget = DefaultIncludeInTarget,
		IncludeInConfig = DefaultIncludeInConfig,
		DefaultIncludeInConfig = DefaultIncludeInConfig,

		Deoptimize = Deoptimize,
		IsDeoptimized = IsDeoptimized,
		GetAbsolutePath = GetAbsolutePath,
		GetWorkingDirectory = GetWorkingDirectory
	}

	TableLock(unit)

	return unit
end
