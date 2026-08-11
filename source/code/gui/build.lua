Unit:Using("../common")
Unit:Using("../../../framework/code/framework/ui")
Unit:Using("../../../framework/code/framework/graphics/renderer")
Unit:Using("../../../framework/code/framework/graphics/gputools")
Unit:Using("../../../framework/code/framework/driver/base_sdl")
Unit:Using("../../../framework/code/framework/driver/app_sdl")
Unit:Using("../../../framework/code/framework/driver/gpu_sdl")
Unit:Using("../../../framework/code/framework/driver/gpu_opengl")
Unit:Using("../../../framework/code/framework/driver/gpu_vulkan")
Unit:Using("../../../framework/code/framework/driver/audio_sdl")
Unit:Using("../../../framework/code/framework/driver/audio_miniaudio")
Unit:Using("../../../framework/code/framework/driver/audio_portaudio")

function Unit:Init()
	self.executable = true
	self.target_name = "aamp"
	self.subsystem = "windowed"
	self.working_directory = "../../data/"
	self.rc_files = { "aamp.rc" }
end
