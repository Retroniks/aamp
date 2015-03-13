if IsPreferredFrameworkPlatformLib("c++11") then
	Unit:Using("../base_c++11")
elseif IsPreferredFrameworkPlatformLib("glfw") then
	Unit:Using("../base_glfw")
else
	Unit:Using("../base_sdl")
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end