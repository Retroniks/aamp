ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.config_ext = config.settings.config_ext .. "_p"
	config.settings.cc.defines:Add("F_CONFIG_RELEASE=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/O2")				-- maximize speed
		config.settings.cc.flags:Add("/GR-")			-- disable rtti
		config.settings.cc.flags:Add("/GS-")			-- disable security checks

		config.settings.link.flags:Add("/OPT:REF")

		config.settings.cc.flags:Add("/Zi")
		config.settings.cc.flags:Add("/FS")
		config.settings.link.flags:Add("/DEBUG")
		config.settings.link.flags:Add("/PROFILE")
	else
		config.settings.cc.flags:Add("-O3")
	end
end
