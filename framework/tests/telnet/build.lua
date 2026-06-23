Unit:Using("../../consoleapp")
Unit:Using("../../base")
Unit:Using("../../driver/net_socket")
Unit:Using("../../network")

function Unit:Init()
	self.executable = true
	self.target_name = "telnet"
end
