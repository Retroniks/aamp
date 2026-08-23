local build_glslang = true

function Unit:Patch(settings, target, config)
	if build_glslang then
		self:DefaultPatch(settings, target, config)
		settings.cc.includes:Add(PathJoin(self.path, "src"))
	else
		settings.link.libs:Add("glslang")
		settings.link.libs:Add("glslang-default-resource-limits")
		settings.link.libs:Add("GenericCodeGen")
		settings.link.libs:Add("MachineIndependent")
		settings.link.libs:Add("OSDependent")
		settings.link.libs:Add("SPIRV")
	end
end

function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	if build_glslang then
		SettingsUtil.DisableWarnings(settings)
	end
end

function Unit:Build(settings)
	if build_glslang then
		local osdependent = "Unix"
		if family == "windows" then
			osdependent = "Windows"
		end

		local src = CollectRecursive(
			PathJoin(self.path, "src/glslang/GenericCodeGen/*.cpp"),
			PathJoin(self.path, "src/glslang/MachineIndependent/*.cpp"),
			PathJoin(self.path, "src/glslang/OSDependent/" .. osdependent .. "/*.cpp"),
			PathJoin(self.path, "src/glslang/ResourceLimits/*.cpp"),
			PathJoin(self.path, "src/SPIRV/*.cpp")
		)

		local obj = Compile(settings, src)
		local bin = StaticLibrary(settings, self.path, obj)
	end
end
