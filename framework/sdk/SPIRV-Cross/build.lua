function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "include"))
end

function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	settings.cc.defines:Add("SPIRV_CROSS_EXCEPTIONS_TO_ASSERTIONS=1")
	settings.cc.defines:Add("SPIRV_CROSS_C_API_GLSL=1")
	settings.cc.defines:Add("SPIRV_CROSS_C_API_HLSL=1")
	settings.cc.defines:Add("SPIRV_CROSS_C_API_MSL=1")

	SettingsUtil.DisableWarnings(settings)
end

function Unit:Build(settings)
	local src = Collect(PathJoin(self.path, "src/*.cpp"))
	local obj = Compile(settings, src)
	local bin = StaticLibrary(settings, self.path, obj)
end