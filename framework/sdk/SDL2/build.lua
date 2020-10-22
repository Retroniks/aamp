function Unit:Init()
	-- Empty to disable static library building 
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		if settings.target_64bit then
			settings.link.libpath:Add(PathJoin(self.path, "lib/x64/"))
		else
			settings.link.libpath:Add(PathJoin(self.path, "lib/x86/"))
		end
	elseif family == "unix" then
		settings.cc.includes:Add("/usr/include/SDL2")
	end

	settings.link.libs:Add("SDL2")
	settings.cc.defines:Add("F_PLATFORM_SDL=1")
end