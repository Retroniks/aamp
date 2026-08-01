ImportConfig("preset_codegen_optimize_debug.lua")
ImportConfig("preset_debug_info.lua")
ImportConfig("preset_debug_defines.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")
	end

	DisableWarningsInDevelopmentDebug(self.settings)
end