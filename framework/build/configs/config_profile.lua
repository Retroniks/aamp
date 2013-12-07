ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.config_ext = config.settings.config_ext .. "_p" 
	
	config.settings.cc.defines:Add("F_CONFIG_RELEASE=1")
	config.settings.cc.defines:Add("F_ENABLE_PROFILE=1")

	if settings.compiler_family == "cl" then
		config.settings.cc.flags:Add("/MT")
		config.settings.cc.flags:Add("/O2")			-- maximize speed
		config.settings.cc.flags:Add("/GR-")		-- disable rtti
		config.settings.cc.flags:Add("/GS-")		-- disable security checks
		config.settings.cc.flags:Add("/GL")			-- global optimizations

		config.settings.lib.flags:Add("/LTCG")		-- link-time code generation
		config.settings.link.flags:Add("/LTCG")		-- link-time code generation

		config.settings.cc.flags:Add("/Z7")
		config.settings.link.flags:Add("/DEBUG")
	end
end
