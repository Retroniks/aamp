ImportConfig("preset_codegen_debug.lua")
ImportConfig("preset_debug_info.lua")
ImportConfig("preset_debug_defines.lua")
ImportConfig("preset_static_analysis.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_ANALYZE=1")
end