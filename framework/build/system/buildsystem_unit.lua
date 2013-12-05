Import(PathJoin(ModulePath(), "buildsystem_batch.lua"))

function IsUsing(self, other_unit)
	for name,unit in pairs(buildsystem.units) do
		if name == other_unit then
			return true
		end
	end

	return false
end

function Using(self, other_unit)
	table.insert(self.using_table, PathFilename(other_unit))
	AddUnit(PathJoin(self.path, other_unit))
end

function UsingHeaders(self, other_unit)
	table.insert(self.usingheaders_table, PathFilename(other_unit))
end

function DefaultInit(self)
	self.static_library = true
end

function DefaultPatchHeaders(self, settings)
end

function DefaultPatch(self, settings)
	self:PatchHeaders(settings)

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
			CopyFile(PathJoin(PathJoin(_bam_path, self.postcopy), PathFilename(output)), output)
		else
			for _,dst in pairs(self.postcopy) do
				CopyFile(PathJoin(PathJoin(_bam_path, dst), PathFilename(output)), output)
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
	unit.usingheaders_table = {}
	unit.UsingHeaders = UsingHeaders
	unit.settings = {}

	unit.Init = DefaultInit
	unit.DefaultInit = DefaultInit
	unit.PatchHeaders = DefaultPatchHeaders
	unit.DefaultPatchHeaders = DefaultPatchHeaders
	unit.Patch = DefaultPatch
	unit.DefaultPatch = DefaultPatch
	unit.PatchLocal = DefaultPatchLocal
	unit.DefaultPatchLocal = DefaultPatchLocal
	unit.Build = DefaultBuild
	unit.DefaultBuild = DefaultBuild

	return unit
end
