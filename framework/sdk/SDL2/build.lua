function Unit:Init()
	self:DefaultInit()
	self.static_library = false
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		if settings.target_64bit then
			settings.link.libpath:Add(PathJoin(self.path, "lib/x64/"))
		else
			settings.link.libpath:Add(PathJoin(self.path, "lib/x86/"))
		end

		settings.cc.includes:Add(PathJoin(self.path, "../"))
	elseif platform == "linux" then
		settings.cc.includes:Add("/usr/include/SDL2")
	end

	settings.link.libs:Add("SDL2")
	settings.cc.defines:Add("F_PLATFORM_SDL=1")
end