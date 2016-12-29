ImportConfig("preset_common.lua")

function Config.Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/Zo")				-- debug optimized builds
		config.settings.cc.flags:Add("/Z7")				-- debug information
		config.settings.cc.flags:Add("/Oy-")			-- disable frame-pointer omission
		config.settings.link.flags:Add("/DEBUG")
	else
		config.settings.cc.flags:Add("-g")				-- debug information
	end
end
