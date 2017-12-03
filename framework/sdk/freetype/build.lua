function Unit:Init()
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		settings.link.libs:Add(PathJoin(self.path, "lib/freetype26MT"))
	elseif family == "unix" then
		settings.link.libs:Add("freetype")
	end

	settings.cc.includes:Add(PathJoin(self.path, "include/."))
end

function Unit:Build()
end