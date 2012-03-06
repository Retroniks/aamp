--Unit:Using("../sdk/sdl")
Unit:Using("../sdk/glfw")

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../."))
end