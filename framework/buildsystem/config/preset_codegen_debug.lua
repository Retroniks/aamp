ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("DEBUG=1")
	self.settings.cc.defines:Add("_DEBUG=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/MTd")								-- debug runtime
		self.settings.cc.flags:Add("/Od")								-- disable optimizations
		self.settings.cc.flags:Add("/Oi")								-- enable intrinsic
		self.settings.cc.flags:Add("/RTC1")								-- enable run-time checks
		self.settings.link.flags:Add("/NODEFAULTLIB:libcmt")			-- ignore release runtime in precompiled SDL3 libs
	else
		self.settings.cc.flags:Add("-Wno-unused-variable")				-- disable "unused variable" in dev
	end
end