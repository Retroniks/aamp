Unit:Using("../../base")
Unit:Using("../../app")
Unit:Using("../../graphics/gpu")
Unit:Using("../../driver/base_sdl")
Unit:Using("../../driver/app_sdl")
Unit:Using("../../driver/gpu_opengl_sdl")

function Unit:Init()
	self.executable = true
	self.target_name = "testbed"
	self.post_copy = ""
end