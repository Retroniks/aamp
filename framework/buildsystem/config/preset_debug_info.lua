ImportConfig("preset_common.lua")

function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/Zo")				-- debug optimized builds
		self.settings.cc.flags:Add("/Z7")				-- debug information
		self.settings.cc.flags:Add("/Oy-")				-- disable frame-pointer omission
		self.settings.link.flags:Add("/DEBUG")
	else
		self.settings.cc.flags:Add("-g")				-- debug information
	end
end