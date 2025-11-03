local build_glslang = family == "windows"
local build_glslang_version = "16.0.0"

function Unit:Patch(settings, target, config)
	if build_glslang then
		self:DefaultPatch(settings, target, config)
		settings.cc.includes:Add(PathJoin(self.path, build_glslang_version))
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
		local src = CollectRecursive(
			PathJoin(self.path, build_glslang_version .. "/glslang/CInterface/*.cpp"),
			PathJoin(self.path, build_glslang_version .. "/glslang/GenericCodeGen/*.cpp"),
			PathJoin(self.path, build_glslang_version .. "/glslang/MachineIndependent/*.cpp"),
			PathJoin(self.path, build_glslang_version .. "/glslang/OSDependent/Windows/*.cpp"),
			PathJoin(self.path, build_glslang_version .. "/glslang/ResourceLimits/*.cpp"),
			PathJoin(self.path, build_glslang_version .. "/SPIRV/*.cpp")
		)

		local obj = Compile(settings, src)
		local bin = StaticLibrary(settings, self.path, obj)
	end
end