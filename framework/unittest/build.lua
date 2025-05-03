Unit:Using("../app")
Unit:Using("../base")
Unit:Using("../terminal")
Unit:Using("../driver/base_c++11")
Unit:Using("../sdk/miniz")

function Unit:Init()
	self.executable = true
	self.target_name = "unittester"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end