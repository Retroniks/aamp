Unit:Using("../../framework/consoleapp")
Unit:Using("../../framework/base")
Unit:Using("../../framework/driver/net_socket")
Unit:Using("../../framework/network")

function Unit:Init()
	self.executable = true
	self.subsystem = "console"
	self.target_name = "telnet"
end
