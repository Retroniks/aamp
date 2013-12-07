Unit:Using("../../app")
Unit:Using("../../base")
Unit:Using("../../audio")
Unit:Using("../../terminal")
Unit:Using("../../drv/audio_portaudio")
Unit:Using("../../drv/input_winconsole")
Unit:Using("../../drv/input_nixconsole")

function Unit:Init()
	self.static_library = false
	self.executable = true
	self.postcopy = ""
end

function Unit:Patch()
	self:DefaultPatch()

	if settings.compiler_family == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end