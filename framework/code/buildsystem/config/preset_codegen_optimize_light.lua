ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/MT")								-- runtime
		self.settings.cc.flags:Add("/O1")								-- maximize speed
	else
		self.settings.cc.flags:Add("-O1")								-- maximize speed
	end
end