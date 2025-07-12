ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/fsanitize=address")				-- ASan
		self.settings.cc.flags:Add("/wd6255")							-- disable "_alloca indicates failure by raising a stack overflow exception"
	else
		self.settings.cc.flags:Add("-fno-omit-frame-pointer")			-- disable frame-pointer omission
		self.settings.cc.flags:Add("-fsanitize=address")				-- ASan
		self.settings.cc.flags:Add("-fsanitize=undefined")				-- UBSan
		self.settings.cc.flags:Add("-fno-sanitize-recover=all")			-- exit on first error
	end
end