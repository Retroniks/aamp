Unit:Using("../../app")
Unit:Using("../../base")
Unit:Using("../../terminal")
Unit:Using("../../graphics")
Unit:Using("../../driver/input_winconsole")

function Unit:Init()
	self.executable = true
	self.post_copy = ""
end
