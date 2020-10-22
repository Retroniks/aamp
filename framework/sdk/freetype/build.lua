function Unit:Init()
	-- Empty to disable static library building
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		settings.cc.includes:Add(PathJoin(self.path, "include/."))
		settings.link.libs:Add(PathJoin(self.path, "lib/freetype26MT"))
	elseif family == "unix" then
		settings.cc.includes:Add("/usr/include/freetype2")
		settings.link.libs:Add("freetype")
	end
end	