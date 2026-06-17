Unit:Using("../../consoleapp")
Unit:Using("../../base")
Unit:Using("../../driver/base_std")
Unit:Using("../../driver/consoleapp_win")
Unit:Using("../../driver/consoleapp_posix")

function Unit:Init()
	self.executable = true
	self.target_name = "benchmark"
end
