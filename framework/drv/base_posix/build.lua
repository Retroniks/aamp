if IsPreferredFrameworkPlatformLib(PlatformLib.GLFW) then
	Unit:Using("../base_glfw")
else
	Unit:Using("../base_sdl")
end

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end