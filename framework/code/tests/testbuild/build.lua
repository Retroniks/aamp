-- Comprehensive build that includes all framework modules to ensure
-- everything compiles. This is particularly useful for testing modules
-- that aren't included in other test projects.

Unit:Using("../../framework/app")
Unit:Using("../../framework/audio/base")
Unit:Using("../../framework/audio/decoder")
Unit:Using("../../framework/audio/encoder")
Unit:Using("../../framework/audio/dsp")
Unit:Using("../../framework/audio/mod")
Unit:Using("../../framework/base")
Unit:Using("../../framework/consoleapp")
Unit:Using("../../framework/graphics/gpu")
Unit:Using("../../framework/graphics/raster")
Unit:Using("../../framework/graphics/renderer")
Unit:Using("../../framework/graphics/text")
Unit:Using("../../framework/graphics/util")
Unit:Using("../../framework/input")
Unit:Using("../../framework/network")
Unit:Using("../../framework/ui")
Unit:Using("../../../sdk/freetype")
Unit:Using("../../../sdk/miniaudio")
Unit:Using("../../../sdk/miniz")
Unit:Using("../../../sdk/portaudio")
Unit:Using("../../../sdk/SDL3")
Unit:Using("../../../sdk/stb_image")
Unit:Using("../../../sdk/tlsf")

Unit:Using("../../framework/driver/app_sdl")
Unit:Using("../../framework/driver/audio_miniaudio")
Unit:Using("../../framework/driver/audio_portaudio")
Unit:Using("../../framework/driver/audio_sdl")
Unit:Using("../../framework/driver/audio_stub")
Unit:Using("../../framework/driver/base_std")
Unit:Using("../../framework/driver/base_sdl")
Unit:Using("../../framework/driver/base_win")
Unit:Using("../../framework/driver/gpu_opengl")
Unit:Using("../../framework/driver/gpu_vulkan")
Unit:Using("../../framework/driver/gpu_sdl")
Unit:Using("../../framework/driver/gpu_stub")
Unit:Using("../../framework/driver/input_stub")
Unit:Using("../../framework/driver/net_socket")

if family == "windows" then
	Unit:Using("../../framework/driver/app_win")
	Unit:Using("../../framework/driver/consoleapp_win")
else
	Unit:Using("../../framework/driver/base_posix")
	Unit:Using("../../framework/driver/app_posix")
	Unit:Using("../../framework/driver/consoleapp_posix")
end

function Unit:Init()
	self.executable = true
	self.subsystem = "windowed"
	self.target_name = "testbuild"
end
