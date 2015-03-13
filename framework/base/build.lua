Unit:Using("../sdk/tlsf")

if family == "windows" then
	Unit:Using("../driver/base_win")
else
	Unit:Using("../driver/base_posix")
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "unix" then
		settings.link.libs:Add("atomic")
		settings.link.libs:Add("pthread")
	end

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../."))
end