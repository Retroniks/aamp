ImportConfig("preset_codegen_optimize_speed.lua")
ImportConfig("preset_codegen_ltcg.lua")
ImportConfig("preset_no_debug.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_PROFILE=1")

	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.link.flags:Add("/PROFILE")
	end
end