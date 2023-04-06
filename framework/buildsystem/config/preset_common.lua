function Config.Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		config.settings.cc.flags:Add("/W3")				-- warning level
		config.settings.cc.flags:Add("/WX")				-- warnings as errors
		config.settings.cc.flags:Add("/GF")				-- enable string pooling
		config.settings.cc.flags:Add("/GA")				-- optimize for windows
		config.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		config.settings.cc.flags:Add("/fp:fast")		-- fast floating point
	else
		target.settings.cc.flags:Add("-msse4.1")
	end
end