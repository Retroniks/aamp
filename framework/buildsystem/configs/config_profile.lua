ImportConfig("preset_common.lua")
ImportConfig("preset_release.lua")

function Config.Execute()
	config.settings.config_ext = config.settings.config_ext .. "_p"
	config.settings.cc.defines:Add("F_ENABLE_PROFILE=1")

	if config.settings.compiler == "cl" then
		config.settings.link.flags:Add("/PROFILE")
	end
end
