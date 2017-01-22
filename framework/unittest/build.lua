Unit:Using("../app")
Unit:Using("../base")
Unit:Using("../terminal")
Unit:Using("../driver/base_c++11")
Unit:Using("../sdk/miniz")

function Unit:Init()
	self.executable = true
	self.targetname = "unittester"
	self.postcopy = { "workspace" }
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end