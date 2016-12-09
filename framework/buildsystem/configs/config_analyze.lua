ImportConfig("preset_debug.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_a"

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/analyze")
	end
end
