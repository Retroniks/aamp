function Config:Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/MT")
		config.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		config.settings.cc.flags:Add("/W3")				-- warning level
		config.settings.cc.flags:Add("/WX")				-- warnings as errors
		config.settings.cc.flags:Add("/GF")				-- enable string pooling
		config.settings.cc.flags:Add("/GA")				-- optimize for windows
		config.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		config.settings.cc.flags:Add("/fp:fast")		-- fast floating point

		config.settings.cc.flags:Add("/wd4018")			-- disable 'signed/unsigned mismatch'
		config.settings.cc.flags:Add("/wd4530")			-- disable 'C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc'
		config.settings.lib.flags:Add("/ignore:4221")	-- disable 'no public symbols found'
	end
end
