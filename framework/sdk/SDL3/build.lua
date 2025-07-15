function Unit:Init()
	self:DefaultInit()
	self.static_library = false
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.link.flags:Add("/NODEFAULTLIB:libcmt") -- Ignore defualt library in precompiled SDL3
		settings.link.libpath:Add(PathJoin(self.path, "lib/x64/"))
		settings.cc.includes:Add(PathJoin(self.path, "../"))
	elseif platform == "linux" then
		settings.cc.includes:Add("/usr/include/SDL3")
	end

	settings.link.libs:Add("SDL3")
	settings.cc.defines:Add("F_PLATFORM_SDL=1")
end