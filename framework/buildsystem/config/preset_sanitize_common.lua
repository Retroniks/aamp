ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-fno-omit-frame-pointer")			-- disable frame-pointer omission
		self.settings.cc.flags:Add("-fno-sanitize-recover=all")			-- exit on first error
	end
end