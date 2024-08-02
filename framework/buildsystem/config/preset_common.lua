function Config.Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags_cxx:Add("/std:c++20")	-- C++ standard
		config.settings.cc.flags:Add("/permissive-")	-- Standards conformance
		config.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		config.settings.cc.flags:Add("/W3")				-- warning level
		config.settings.cc.flags:Add("/WX")				-- warnings as errors
		config.settings.cc.flags:Add("/GF")				-- enable string pooling
		config.settings.cc.flags:Add("/GA")				-- optimize for windows
		config.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		config.settings.cc.flags:Add("/fp:fast")		-- fast floating point

		config.settings.cc.flags:Add("/wd4018")			-- disable "signed/unsigned mismatch"
	else
		config.settings.cc.flags_cxx:Add("-std=c++20")
		config.settings.cc.flags_cxx:Add("-fno-exceptions")
		config.settings.cc.flags:Add("-ansi")
		config.settings.cc.flags:Add("-Wall")
		config.settings.cc.flags:Add("-Werror")

		config.settings.cc.flags:Add("-Wno-switch");

		if config.settings.compiler == "clang" then
			config.settings.cc.flags:Add("-Wno-logical-op-parentheses")
			config.settings.cc.flags:Add("-Wno-assume")
		elseif config.settings.compiler == "gcc" then
			config.settings.cc.flags:Add("-Wno-sign-compare")
			config.settings.cc.flags:Add("-Wno-parentheses")
		end
	end
end