ImportConfig("preset_codegen_debug.lua")
ImportConfig("preset_debug_info.lua")
ImportConfig("preset_sanitize_undefined.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_DEBUG=1")
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
end