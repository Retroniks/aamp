Unit:Using("../../framework/consoleapp")
Unit:Using("../../framework/base")
Unit:Using("../../framework/audio/base")
Unit:Using("../../framework/audio/decoder")
Unit:Using("../../framework/audio/dsp")
Unit:Using("../../framework/audio/mod")
Unit:Using("../../framework/graphics/raster")
Unit:Using("../../framework/graphics/spatial")
Unit:Using("../../framework/driver/net_socket")
Unit:Using("../../framework/ui")
Unit:Using("../../../sdk/miniz")

function Unit:Init()
	self.executable = true
	self.subsystem = "console"
	self.target_name = "unittest"
end
