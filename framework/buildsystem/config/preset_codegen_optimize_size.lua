ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/MT")								-- runtime
		self.settings.cc.flags:Add("/O1")								-- minimize size (implies /Os)
	else
		self.settings.cc.flags:Add("-Os")								-- minimize size
	end
end
