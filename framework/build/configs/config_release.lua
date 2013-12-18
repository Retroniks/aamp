ImportConfig("config_common.lua")

function Config:Execute()
	config.settings.cc.defines:Add("F_CONFIG_RELEASE=1")

	local ltcg = true

	if config.settings.compiler_family == "cl" then
		config.settings.cc.flags:Add("/O2")			-- maximize speed
		config.settings.cc.flags:Add("/GR-")		-- disable rtti
		config.settings.cc.flags:Add("/GS-")		-- disable security checks
		config.settings.cc.flags:Add("/d2Zi+")		-- debug optimized builds

		config.settings.cc.flags:Add("/GL")			-- global optimizations
		config.settings.lib.flags:Add("/LTCG")		-- link-time code generation
		config.settings.link.flags:Add("/LTCG")		-- link-time code generation
		config.settings.link.flags:Add("/OPT:REF")
	else
		config.settings.cc.flags:Add("-O3")
	end
end
