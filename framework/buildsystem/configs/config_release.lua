ImportConfig("config_common.lua")

function Config.Execute()
	config.settings.cc.defines:Add("F_CONFIG_RELEASE=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/O2")				-- maximize speed
		config.settings.cc.flags:Add("/GR-")			-- disable rtti
		config.settings.cc.flags:Add("/GS-")			-- disable security checks
		config.settings.cc.flags:Add("/Ob1")			-- Fixes VS2015 C1001 error (REMOVE WHEN POSSIBLE)

		config.settings.cc.flags:Add("/GL")				-- global optimizations
		config.settings.lib.flags:Add("/LTCG")			-- link-time code generation
		config.settings.link.flags:Add("/LTCG")			-- link-time code generation
		config.settings.link.flags:Add("/OPT:REF")
	elseif config.settings.compiler == "clang" then
		config.settings.cc.flags:Add("-O3")
	else
		config.settings.cc.flags:Add("-O2")
	end
end
