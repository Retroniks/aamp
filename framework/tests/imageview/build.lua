Unit:Using("../../app")
Unit:Using("../../base")
Unit:Using("../../terminal")
Unit:Using("../../graphics")
Unit:Using("../../drv/input_winconsole")

function Unit:Init()
	self.static_library = false
	self.executable = true
	self.postcopy = ""
end
