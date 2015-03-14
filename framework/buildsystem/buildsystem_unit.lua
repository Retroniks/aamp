Import(PathJoin(ModulePath(), "buildsystem_batch.lua"))

function UnitNameFromFullPath(fullpath)
	local dir = PathFilename(PathDir(fullpath))
	local unit = PathFilename(fullpath)
	return dir .. "_" .. unit
end

function IsUsing(self, other_unit)
	local other_fullpath = PathJoin(self.path, other_unit)
	local other_name = UnitNameFromFullPath(other_fullpath)

	for name,unit in pairs(buildsystem.units) do
		if name == other_name then
			return true
		end
	end

	return false
end

function Using(self, other_unit)
	local other_fullpath = PathJoin(self.path, other_unit)
	local other_name = UnitNameFromFullPath(other_fullpath)

	table.insert(self.using_table, other_name)

	AddUnit(other_fullpath)
end

function DefaultInit(self)
	self.static_library = true
end

function DefaultPatch(self, settings)
	if self.shared_library or self.static_library then
		settings.link.libs:Add(self.targetname .. settings.config_ext)
	end
end

function DefaultPatchLocal(self, settings)
end

function DefaultBuild(self)
	local c_src = CollectRecursive(PathJoin(self.path, "*.c"))
	local cpp_src = CollectRecursive(PathJoin(self.path, "*.cpp"))
	local output = nil

	if self.batchbuild then
		cpp_src = BatchCFiles(cpp_src, "unit_" .. self.targetname, 12)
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
	
	-- post copy
	if self.postcopy ~= nil then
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

function NewUnit(name, path)
	unit = {}
	unit.path = path
	unit.targetname = name
	unit.static_library = false
	unit.shared_library = false
	unit.executable = false
	unit.postcopy = nil
	unit.batchbuild = not true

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

	return unit
end
