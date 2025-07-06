ImportConfig("preset_codegen_optimize_speed.lua")
ImportConfig("preset_debug_info.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.config_ext = "_o"
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
end