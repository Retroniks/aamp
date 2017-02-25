Import("buildsystem_util.lua")
Import("buildsystem_batch.lua")

-- -----------------------------------------------------------------
-- Function:	GetNameFromPath
-- Description: N/A
-- -----------------------------------------------------------------
function GetNameFromPath(path)
	-- remove leading /
	path = string.gsub(Path(path), "^/", "")
	-- remove ../
	path = string.gsub(Path(path), "%../", "")

	return path
end

-- -----------------------------------------------------------------
-- Function:	IsUsing
-- Description: N/A
-- -----------------------------------------------------------------
function IsUsing(self, other_unit)
	local other_path = PathJoin(ModulePath(), other_unit)

	for path,unit in pairs(buildsystem.units) do
		if path == other_path then
			return true
		end
	end

	return false
end

-- -----------------------------------------------------------------
-- Function:	Using
-- Description: N/A
-- -----------------------------------------------------------------
function Using(self, other_unit)
	local other_path = PathJoin(ModulePath(), other_unit)

	table.insert(self.using_table, other_path)

	AddUnit(other_unit)
end

-- -----------------------------------------------------------------
-- Function:	DefaultInit
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultInit(self)
	self.static_library = true
end

-- -----------------------------------------------------------------
-- Function:	DefaultPatch
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultPatch(self, settings)
	if self.shared_library or self.static_library then
		if settings.compiler == "gcc" or settings.compiler == "clang" then
			local libfile = PathJoin(PathDir(self.targetname), "lib" .. PathFilename(self.targetname) .. ".a")
			settings.link.extrafiles:Add(PathJoin(config.outdir, libfile))
		else
			settings.link.libs:Add(PathJoin(config.outdir, self.targetname))
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultPatchLocal
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultPatchLocal(self, settings)
	if IsUnitDeoptimized(config.name, self.targetname) then
		SettingsUtil.Deoptimize(settings)
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultBuild
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultBuild(self)
	local c_src = CollectRecursive(PathJoin(self.path, "*.c"))
	local cpp_src = CollectRecursive(PathJoin(self.path, "*.cpp"))
	local output = nil

	if self.batchbuild then
		cpp_src = BatchCFiles(cpp_src, "unit_" .. self.targetname, 64)
	end

	if next(c_src) ~= nil or next(cpp_src) ~= nil then
		local obj = Compile(self.settings, c_src, cpp_src)
		if self.static_library then
			output = StaticLibrary(self.settings, self.targetname, obj)
		elseif self.shared_library then
			output = SharedLibrary(self.settings, self.targetname, obj)
		elseif self.executable then
			output = Link(self.settings, self.targetname, obj)
		end
	end

	self:PostBuild(output)
end

-- -----------------------------------------------------------------
-- Function:	DefaultPostBuild
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultPostBuild(self, output)
	-- post copy
	if self.postcopy ~= nil and ScriptArgs["nopostcopy"] ~= "1" then
		if type(self.postcopy) == "string" then
			local dest = PathJoin(PathJoin(_bam_path, self.postcopy), PathFilename(output))
			CopyFile(dest, output)
		else
			for _,postcopy in pairs(self.postcopy) do
				local dest = PathJoin(PathJoin(_bam_path, postcopy), PathFilename(output))
				CopyFile(dest, output)
			end
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	DefaultIncludeInTarget
-- Description: N/A
-- -----------------------------------------------------------------
function DefaultIncludeInTarget(self, target)
	return true
end

-- -----------------------------------------------------------------
-- Function:	NewUnit
-- Description: N/A
-- -----------------------------------------------------------------
function NewUnit(path)
	unit = {}
	unit.path = path
	unit.targetname = GetNameFromPath(path)
	unit.static_library = false
	unit.shared_library = false
	unit.executable = false
	unit.postcopy = nil
	unit.batchbuild = ScriptArgs["batchbuild"] == "1"

	unit.using_table = {}
	unit.IsUsing = IsUsing
	unit.Using = Using
	unit.settings = {}

	unit.Init = DefaultInit
	unit.DefaultInit = DefaultInit
	unit.Patch = DefaultPatch
	unit.DefaultPatch = DefaultPatch
	unit.PatchLocal = DefaultPatchLocal
	unit.DefaultPatchLocal = DefaultPatchLocal
	unit.Build = DefaultBuild
	unit.DefaultBuild = DefaultBuild
	unit.PostBuild = DefaultPostBuild
	unit.DefaultPostBuild = DefaultPostBuild
	unit.IncludeInTarget = DefaultIncludeInTarget
	unit.DefaultIncludeInTarget = DefaultIncludeInTarget

	return unit
end