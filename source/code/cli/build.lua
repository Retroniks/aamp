Unit:Using("../common")
Unit:Using("../../framework/app")
Unit:Using("../../framework/audio")
Unit:Using("../../framework/terminal")
Unit:Using("../../framework/driver/base_c++11")
Unit:Using("../../framework/driver/audio_portaudio")
Unit:Using("../../framework/driver/input_winconsole")
Unit:Using("../../framework/driver/input_nixconsole")

function Unit:Init()
	self.executable = true
	self.targetname = "aamp_cli"
	self.postcopy = "workspace"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end