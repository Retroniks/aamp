Unit:Using("../../app")
Unit:Using("../../base")
Unit:Using("../../audio")
Unit:Using("../../terminal")
Unit:Using("../../drv/audio_portaudio")
Unit:Using("../../drv/input_winconsole")
Unit:Using("../../sdk/glfw")
Unit:Using("../../sdk/portaudio")

function Unit:Init()
	self.static_library = false
	self.executable = true
	self.postcopy = ""
end
