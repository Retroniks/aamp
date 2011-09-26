ImportConfig("common.lua")

function Config:Execute()	
	config.settings.config_ext = "_d"
	config.settings.cc.defines:Add("F_CONF_DEBUG")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT")
--	config.settings.cc.defines:Add("F_ENABLE_PROFILER")
--	config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG")

	if config.settings.cc.exe_c == "cl" then
		config.settings.cc.flags:Add("/RTC1")			-- enable run-time checks
	end
end
