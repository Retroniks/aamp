function Unit:Init()
	self:DefaultInit()
	self.static_library = false
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.cc.includes:Add(self.path)
		settings.cc.includes:Add(PathJoin(self.path, "freetype2"))
		settings.link.libs:Add(PathJoin(self.path, "lib/freetype26MT"))
	elseif platform == "freebsd" then
		settings.cc.includes:Add("/usr/local/include/freetype2")
		settings.link.libs:Add("freetype")
	elseif platform == "linux" then
		settings.cc.includes:Add("/usr/include/freetype2")
		settings.link.libs:Add("freetype")
	end
end	
