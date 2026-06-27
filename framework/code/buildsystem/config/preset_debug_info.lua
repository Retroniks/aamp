ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/Z7")								-- debug information
		self.settings.cc.flags:Add("/Zo")								-- debug optimized builds
		self.settings.cc.flags:Add("/Oy-")								-- disable frame-pointer omission
		self.settings.link.flags:Add("/DEBUG")							-- debug information
	else
		self.settings.cc.flags:Add("-g")								-- debug information
	end
end