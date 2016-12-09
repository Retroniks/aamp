ImportConfig("preset_release.lua")
ImportConfig("preset_debug_info.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_p"
	config.settings.cc.defines:Add("F_PROFILE=1")

	if config.settings.compiler == "cl" then
		config.settings.link.flags:Add("/PROFILE")
	end
end
