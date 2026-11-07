Unit:Using("../SPIRV-Cross")

function Unit:Init()
	self:DefaultInit()

	self.static_library = false
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.link.libpath:Add(PathJoin(self.path, "lib"))
		settings.cc.includes:Add(PathJoin(self.path, "include"))
		settings.cc.defines:Add("F_WITH_SDL_SHADERCROSS=1")
		settings.link.libs:Add("SDL3_shadercross-static")

		-- SDL3_shadercross static library dependencies
		settings.link.libs:Add("dxcompiler")
	end
end