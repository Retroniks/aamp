-- -----------------------------------------------------------------
-- Function:	Using
-- Description: N/A
-- -----------------------------------------------------------------
local function Using(self, other_unit)
	local other_path = PathJoin(PathUtil.ModulePath(), other_unit)

	table.insert(self.using_table, other_path)

	BuildSystem:AddUnit(other_unit)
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
local function DefaultPatch(self, settings)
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
local function DefaultPatchLocal(self, settings)
	if self:IsDeoptimized(config.name) then
		print("buildsystem: unit '" .. self.path .. "' is deoptimized in config '" .. config.name .. "'")
		SettingsUtil.Deoptimize(settings)
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultRequireBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultRequireBuild(self)
	return self.static_library or self.shared_library or self.executable
end

-- -----------------------------------------------------------------
-- Function:	DefaultBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultBuild(self)
	local c_src = CollectRecursive(PathJoin(self.path, "*.c"))
	local cpp_src = CollectRecursive(PathJoin(self.path, "*.cpp"))
	local output = nil

	if next(c_src) ~= nil or next(cpp_src) ~= nil then
		local obj = Compile(self.settings, c_src, cpp_src)
		if self.static_library then
			output = StaticLibrary(self.settings, self.path, obj)
		elseif self.shared_library then
			output = SharedLibrary(self.settings, self.path, obj)
		elseif self.executable then
			output = Link(self.settings, PathJoin(self.path, self.target_name), obj)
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
	if self.executable and self.post_copy ~= nil and GetScriptArgBool("build.post_copy", true) then
		for _,postcopy in ipairs(self.post_copy) do
			local dest = PathJoin(postcopy, PathFilename(output))
			CopyFile(dest, output)
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultIncludeInTarget
-- Description: N/A
-- -----------------------------------------------------------------
local function DefaultIncludeInTarget(self, target)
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
-- Function:	GetWorkingDirectory
-- Description: N/A
-- -----------------------------------------------------------------
local function GetWorkingDirectory(self)
	-- self.path is relative to cwd
	-- self.working_directory is relative to unit directory
	local unit_path = PathJoin(PathUtil.CWD(), self.path)
	return PathJoin(unit_path, self.working_directory)
end

-- -----------------------------------------------------------------
-- Function:	NewUnit
-- Description: N/A
-- -----------------------------------------------------------------
function NewUnit(path)
	unit = {}
	unit.path = path
	unit.target_name = ""
	unit.executable = false
	unit.static_library = false
	unit.shared_library = false
	unit.working_directory = ""
	unit.deoptimized_configs = {}
	unit.post_copy = { PathUtil.WorkspacePath() }

	unit.settings = {}
	unit.using_table = {}

	unit.Using = Using
	unit.Init = DefaultInit
	unit.DefaultInit = DefaultInit
	unit.Patch = DefaultPatch
	unit.DefaultPatch = DefaultPatch
	unit.PatchLocal = DefaultPatchLocal
	unit.DefaultPatchLocal = DefaultPatchLocal
	unit.RequireBuild = DefaultRequireBuild
	unit.DefaultRequireBuild = DefaultRequireBuild
	unit.Build = DefaultBuild
	unit.DefaultBuild = DefaultBuild
	unit.PostBuild = DefaultPostBuild
	unit.DefaultPostBuild = DefaultPostBuild
	unit.IncludeInTarget = DefaultIncludeInTarget
	unit.DefaultIncludeInTarget = DefaultIncludeInTarget

	unit.Deoptimize = Deoptimize
	unit.IsDeoptimized = IsDeoptimized
	unit.GetWorkingDirectory = GetWorkingDirectory

	TableLock(unit)

	return unit
end