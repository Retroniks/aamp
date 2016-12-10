ImportConfig("preset_optimized.lua")
ImportConfig("preset_debug_info.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_o"
end
