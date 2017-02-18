Unit:Using("../common")
Unit:Using("../../framework/ui")
Unit:Using("../../framework/app")
Unit:Using("../../framework/audio")
Unit:Using("../../framework/sdk/miniz")
Unit:Using("../../framework/driver/base_sdl")
Unit:Using("../../framework/driver/app_sdl")
Unit:Using("../../framework/driver/input_sdl")
Unit:Using("../../framework/driver/gpu_opengl_sdl")
Unit:Using("../../framework/driver/audio_sdl")
Unit:Using("../../framework/driver/audio_portaudio")

function Unit:Init()
	self.executable = true
	self.targetname = "aampg"
	self.postcopy = "workspace"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:windows")
	end
end