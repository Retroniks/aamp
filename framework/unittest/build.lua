Unit:Using("../app")
Unit:Using("../base")
Unit:Using("../driver/base_c++11")
Unit:Using("../driver/consoleapp_win")
Unit:Using("../driver/consoleapp_posix")
Unit:Using("../sdk/miniz")

function Unit:Init()
	self.executable = true
	self.target_name = "unittester"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)
end