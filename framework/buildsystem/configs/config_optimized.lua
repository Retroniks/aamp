ImportConfig("preset_common.lua")
ImportConfig("preset_optimized.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_o"
end
