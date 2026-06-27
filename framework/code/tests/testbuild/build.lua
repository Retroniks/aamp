-- Comprehensive build that includes all framework modules to ensure
-- everything compiles. This is particularly useful for testing modules
-- that aren't included in other test projects.

Unit:Using("../../app")
Unit:Using("../../audio/base")
Unit:Using("../../audio/decoder")
Unit:Using("../../audio/dsp")
Unit:Using("../../audio/mod")
Unit:Using("../../base")
Unit:Using("../../consoleapp")
Unit:Using("../../graphics/gpu")
Unit:Using("../../graphics/raster")
Unit:Using("../../graphics/renderer")
Unit:Using("../../graphics/text")
Unit:Using("../../graphics/util")
Unit:Using("../../input")
Unit:Using("../../network")
Unit:Using("../../ui")
Unit:Using("../../sdk/freetype")
Unit:Using("../../sdk/miniaudio")
Unit:Using("../../sdk/miniz")
Unit:Using("../../sdk/portaudio")
Unit:Using("../../sdk/sdl3")
Unit:Using("../../sdk/stb_image")
Unit:Using("../../sdk/tlsf")

Unit:Using("../../driver/app_sdl")
Unit:Using("../../driver/audio_miniaudio")
Unit:Using("../../driver/audio_portaudio")
Unit:Using("../../driver/audio_sdl")
Unit:Using("../../driver/audio_stub")
Unit:Using("../../driver/base_std")
Unit:Using("../../driver/base_sdl")
Unit:Using("../../driver/base_win")
Unit:Using("../../driver/gpu_opengl")
Unit:Using("../../driver/gpu_vulkan")
Unit:Using("../../driver/gpu_sdl")
Unit:Using("../../driver/gpu_stub")
Unit:Using("../../driver/input_stub")
Unit:Using("../../driver/net_socket")

if family == "windows" then
	Unit:Using("../../driver/app_win")
	Unit:Using("../../driver/consoleapp_win")
else
	Unit:Using("../../driver/base_posix")
	Unit:Using("../../driver/app_posix")
	Unit:Using("../../driver/consoleapp_posix")
end

function Unit:Init()
	self.executable = true
	self.target_name = "testbuild"
end
