ImportConfig("preset_common.lua")
ImportConfig("preset_debug_info.lua")

function Config.Execute()
	config.settings.config_ext = "_a"
	config.settings.cc.defines:Add("F_ANALYZE=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/MTd")			-- TODO: no runtime set by includes
		config.settings.cc.flags:Add("/Ox")
		config.settings.cc.flags:Add("/analyze")
		config.settings.cc.flags:Add("/fsanitize=address")

		config.settings.cc.flags:Add("/wd6255")			-- _alloca indicates failure by raising a stack overflow exception
	else
		config.settings.cc.flags:Add("-fno-omit-frame-pointer")
		config.settings.cc.flags:Add("-fsanitize=address")
		config.settings.link.flags:Add("-fsanitize=address")
	end
end