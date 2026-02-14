Unit:Using("../../app")
Unit:Using("../../base")
Unit:Using("../../driver/base_c++11")
Unit:Using("../../driver/consoleapp_win")
Unit:Using("../../driver/consoleapp_posix")
Unit:Using("../../driver/net_socket")
Unit:Using("../../sdk/miniz")

function Unit:Init()
	self.executable = true
	self.target_name = "unittest"
end