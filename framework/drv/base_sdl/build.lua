Unit:Using("../../sdk/sdl2")

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		settings.link.libs:Add("winmm")
		settings.link.libs:Add("shell32")
	end
end