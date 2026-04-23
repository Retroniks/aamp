Unit:Using("../common")
Unit:Using("../../../framework/ui")
Unit:Using("../../../framework/graphics/renderer")
Unit:Using("../../../framework/graphics/gputools")
Unit:Using("../../../framework/driver/base_sdl")
Unit:Using("../../../framework/driver/app_sdl")
Unit:Using("../../../framework/driver/gpu_sdl")
Unit:Using("../../../framework/driver/gpu_opengl")
Unit:Using("../../../framework/driver/audio_sdl")
Unit:Using("../../../framework/driver/audio_miniaudio")
Unit:Using("../../../framework/driver/audio_portaudio")

function Unit:Init()
	self.executable = true
	self.target_name = "aamp"
	self.working_directory = "../../data/"
	self.rc_files = { "../../data/app/app.rc" }
end