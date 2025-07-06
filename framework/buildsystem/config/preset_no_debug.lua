ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("NDEBUG=1")

	if self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.link.flags:Add("-s")								-- strip symbols
	end
end