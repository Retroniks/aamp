ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.config_ext = config.settings.config_ext .. "_d"

	config.settings.cc.defines:Add("F_CONFIG_DEBUG=1")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
	config.settings.cc.defines:Add("F_NATIVE_RTTI=1")

	if family == "windows" then
		config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")

		config.settings.cc.flags:Add("/MTd")
		config.settings.cc.flags:Add("/Od")				-- disable optimizations
		config.settings.cc.flags:Add("/Z7")				-- debug information
		config.settings.cc.flags:Add("/RTC1")			-- enable run-time checks

		config.settings.link.flags:Add("/DEBUG")
	else
		config.settings.cc.flags:Add("-g")				-- debug information
	end
end
