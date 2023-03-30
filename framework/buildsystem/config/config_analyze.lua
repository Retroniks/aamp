ImportConfig("preset_common.lua")

function Config.Execute()
	config.settings.config_ext = "_a"
	config.settings.cc.defines:Add("F_ANALYZE=1")
	config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/analyze")
	end
end