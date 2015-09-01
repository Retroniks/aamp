Unit:Using("../app")
Unit:Using("../base")
Unit:Using("../terminal")

function Unit:Init()
	self.executable = true
	self.targetname = "unittester"
	self.postcopy = { "./" }
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end