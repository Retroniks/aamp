ImportConfig("preset_codegen_optimize_debug.lua")
ImportConfig("preset_debug_info.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_DEBUG=1")
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")
	end

	DisableWarningsInDevelopmentDebug(self.settings)
end