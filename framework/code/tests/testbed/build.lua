Unit:Using("../../framework/base")
Unit:Using("../../framework/app")
Unit:Using("../../framework/graphics/gpu")
Unit:Using("../../framework/graphics/gputools")
Unit:Using("../../framework/graphics/renderer")
Unit:Using("../../framework/driver/gpu_stub")

function Unit:Init()
	self.executable = true
	self.subsystem = "windowed"
	self.target_name = "testbed"
end
