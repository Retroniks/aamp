ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/MTd")								-- runtime
		self.settings.cc.flags:Add("/Ox")								-- moderate speed
	else
		self.settings.cc.flags:Add("-Og")								-- optimize with debugging in mind
		self.settings.cc.flags:Add("-Wno-unused-variable")				-- disable "unused variable" in dev
	end
end