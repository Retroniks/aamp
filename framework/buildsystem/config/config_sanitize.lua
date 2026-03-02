-- This config includes the address, leak and undefined sanitizers since these can be combined
-- Memory and thread sanitizers can not be combined with others and have to be separated

ImportConfig("preset_codegen_optimize_light.lua")
ImportConfig("preset_debug_info.lua")
ImportConfig("preset_sanitize_address.lua")

if family == "unix" then
	ImportConfig("preset_sanitize_undefined.lua")
end

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_DEBUG=1")
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
end