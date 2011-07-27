ImportConfig("configs/common.lua")

function Config:Execute()	
	config.settings.cc.defines:Add("F_CONF_DEBUG")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT")
--	config.settings.cc.defines:Add("F_ENABLE_PROFILER")
--	config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG")

	if family == "windows" then
		config.settings.cc.flags:Add("/RTC1")			-- enable run-time checks
	end
end
