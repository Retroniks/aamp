Unit:Using("../../base")
Unit:Using("../../app")
Unit:Using("../../graphics/gpu")
Unit:Using("../../graphics/gputools")
Unit:Using("../../graphics/renderer")
Unit:Using("../../driver/base_sdl")
Unit:Using("../../driver/app_sdl")

function Unit:Init()
	self.executable = true
	self.target_name = "testbed"
end
