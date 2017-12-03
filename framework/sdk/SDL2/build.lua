function Unit:Init()
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		if settings.target_64bit then
			settings.link.libpath:Add(PathJoin(self.path, "lib/x64/"))
		else
			settings.link.libpath:Add(PathJoin(self.path, "lib/x86/"))
		end
	end

	settings.link.libs:Add("SDL2")
	settings.cc.defines:Add("F_PLATFORM_SDL=1")
end

function Unit:Build()
end