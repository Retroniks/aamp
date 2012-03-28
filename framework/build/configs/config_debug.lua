ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.config_ext = config.settings.config_ext .. "_d"

--	config.settings.cc.defines:Add("_DEBUG")
	config.settings.cc.defines:Add("F_CONFIG_DEBUG")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT")
--	config.settings.cc.defines:Add("F_ENABLE_PROFILER")
--	config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG")

	if config.settings.cc.exe_c == "cl" then
		config.settings.cc.flags:Add("/MTd")
		config.settings.cc.flags:Add("/Od")				-- disable optimizations
		config.settings.cc.flags:Add("/Z7")				-- debug information
		config.settings.cc.flags:Add("/RTC1")			-- enable run-time checks

		config.settings.link.flags:Add("/DEBUG")
	end
end
