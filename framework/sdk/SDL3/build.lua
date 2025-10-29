function Unit:Init()
	self:DefaultInit()

	self.static_library = false
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.link.libpath:Add(PathJoin(self.path, "lib/x64"))
		settings.cc.includes:Add(PathJoin(self.path, "include"))
	elseif platform == "linux" then
		settings.cc.includes:Add("/usr/include/SDL3")
	end

	settings.link.libs:Add("SDL3")
	settings.cc.defines:Add("F_WITH_SDL3=1")
end