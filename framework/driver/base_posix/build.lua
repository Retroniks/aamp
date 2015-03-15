if IsPreferredFrameworkPlatformLib("c++11") then
	Unit:Using("../base_c++11")
elseif IsPreferredFrameworkPlatformLib("glfw") then
	Unit:Using("../base_glfw")
else
	Unit:Using("../base_sdl")
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)
	
	-- Ubuntu libs: pthread, atomic?
	-- PC-BSD libs: pthread

	--settings.link.libs:Add("atomic")
	settings.link.libs:Add("pthread")

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end