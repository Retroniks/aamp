Unit:Using("../base_sdl")

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end