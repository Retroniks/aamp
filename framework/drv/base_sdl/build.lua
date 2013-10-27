Unit:Using("../../sdk/sdl")

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.link.libs:Add("winmm")
	settings.link.libs:Add("shell32")
end