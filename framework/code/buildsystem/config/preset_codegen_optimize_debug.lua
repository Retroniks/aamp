ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/MDd")								-- runtime
		self.settings.cc.flags:Add("/Oi")								-- enable intrinsic
		self.settings.cc.flags:Add("/Ob2")								-- enable inline functions
		self.settings.link.flags:Add("/NODEFAULTLIB:libcmt")			-- ignore release runtime in precompiled SDL3 libs
	else
		self.settings.cc.flags:Add("-Og")								-- optimize with debugging in mind
	end
end