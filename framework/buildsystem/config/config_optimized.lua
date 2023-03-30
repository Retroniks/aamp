ImportConfig("preset_optimized.lua")
ImportConfig("preset_debug_info.lua")

function Config.Execute()
	config.settings.config_ext = "_o"
	config.settings.cc.defines:Add("F_DEBUG=1")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
end