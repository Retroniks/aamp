Import(PathJoin(ModulePath(), "batch.lua"))

function Using(self, other_unit)
	table.insert(self.using_table, other_unit)
end

function UsingHeaders(self, other_unit)
	table.insert(self.usingheaders_table, other_unit)
end

function DependsOn(self, other_unit)
	AddUnit(PathJoin(self.path, other_unit))
end

function DefaultInit(self)
	self.static_library = true
end

function DefaultPatchHeaders(self, settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../."))
end

function DefaultPatch(self, settings)
	self:PatchHeaders(settings)

	if self.shared_library or self.static_library then
		settings.link.libs:Add(self.targetname)
	end
end

function DefaultBuild(self)
	local c_src = CollectRecursive(PathJoin(self.path, "*.c"))
	local cpp_src = CollectRecursive(PathJoin(self.path, "*.cpp"))

	cpp_src = BatchCFiles(cpp_src, self.targetname, 8)

	if next(c_src) ~= nil or next(cpp_src) ~= nil then
		local obj = Compile(self.settings, c_src, cpp_src)
		if self.static_library then
			local bin = StaticLibrary(self.settings, self.targetname, obj)
		elseif self.shared_library then
			local bin = SharedLibrary(self.settings, self.targetname, obj)
		elseif self.executable then
			local bin = Link(self.settings, self.targetname, obj)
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

	unit.using_table = {}
	unit.Using = Using
	unit.usingheaders_table = {}
	unit.UsingHeaders = UsingHeaders
	unit.DependsOn = DependsOn
	unit.settings = {}

	unit.Init = DefaultInit
	unit.DefaultInit = DefaultInit
	unit.PatchHeaders = DefaultPatchHeaders
	unit.DefaultPatchHeaders = DefaultPatchHeaders
	unit.Patch = DefaultPatch
	unit.DefaultPatch = DefaultPatch
	unit.Build = DefaultBuild
	unit.DefaultBuild = DefaultBuild

	return unit
end
