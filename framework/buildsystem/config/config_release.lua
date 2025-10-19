ImportConfig("preset_codegen_optimize_speed.lua")
ImportConfig("preset_codegen_fpfast.lua")
ImportConfig("preset_codegen_ltcg.lua")
ImportConfig("preset_no_debug.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_RELEASE=1")
end