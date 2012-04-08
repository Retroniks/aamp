
Unit:Using("../sdk/tlsf")
Unit:Using("../drv/base_win")
Unit:Using("../drv/base_glfw")

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../."))
end