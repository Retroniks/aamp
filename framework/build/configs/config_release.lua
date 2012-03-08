ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.cc.defines:Add("F_CONF_RELEASE")

	if family == "windows" then
		config.settings.cc.flags:Add("/MT")
		config.settings.cc.flags:Add("/Ot")			-- favor code speed
		config.settings.cc.flags:Add("/GS-")		-- disable security checks
		config.settings.cc.flags:Add("/GL")			-- global optimizations

		config.settings.lib.flags:Add("/LTCG")		-- link-time code generation

		config.settings.link.flags:Add("/LTCG")		-- link-time code generation
	end
end
