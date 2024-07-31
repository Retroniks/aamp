ImportConfig("preset_common.lua")
ImportConfig("preset_debug_info.lua")

function Config.Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/MTd")			-- debug runtime
		config.settings.cc.flags:Add("/Od")				-- disable optimizations
		config.settings.cc.flags:Add("/RTC1")			-- enable run-time checks
	end
end
