ImportConfig("preset_common.lua")
ImportConfig("preset_debug.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_d"
end
