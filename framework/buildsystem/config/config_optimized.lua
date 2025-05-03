ImportConfig("preset_optimized.lua")
ImportConfig("preset_debug_info.lua")

function Config:Execute()
	self.settings.config_ext = "_o"
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
end