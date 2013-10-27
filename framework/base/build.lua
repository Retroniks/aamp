
Unit:Using("../sdk/tlsf")
--Unit:Using("../drv/base_sdl")
Unit:Using("../drv/base_glfw")

if family == "windows" then
	Unit:Using("../drv/base_win")
else
	Unit:Using("../drv/base_posix")
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "unix" then
		settings.link.libs:Add("atomic")
		settings.link.libs:Add("pthread")
	end
end

function Unit:PatchHeaders(settings)
	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../."))
end