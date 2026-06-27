Unit:Using("../../../../sdk/SDL3")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.link.libs:Add("winmm")
		settings.link.libs:Add("shell32")
	end

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
settings.cc.includes:Add(PathJoin(self.path, "../../../../."))
end