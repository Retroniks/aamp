function Config.Execute()
	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		config.settings.cc.flags:Add("/W3")				-- warning level
		config.settings.cc.flags:Add("/WX")				-- warnings as errors
		config.settings.cc.flags:Add("/GF")				-- enable string pooling
		config.settings.cc.flags:Add("/GA")				-- optimize for windows
		config.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		config.settings.cc.flags:Add("/fp:fast")		-- fast floating point

		config.settings.cc.flags:Add("/wd4018")			-- disable 'signed/unsigned mismatch'
		config.settings.cc.flags:Add("/wd4091")			-- disable ''typedef ': ignored on left of '' when no variable is declared' (VS2015)
		config.settings.cc.flags:Add("/wd4530")			-- disable 'C++ exception handler used, but unwind semantics are not enabled. Specify /EHsc'
		config.settings.cc.flags:Add("/wd4577")			-- disable ''noexcept' used with no exception handling mode specified; termination on exception is not guaranteed. Specify /EHsc' (VS2015)
		config.settings.cc.flags:Add("/wd28251")		-- disable 'Inconsistent annotation for 'new[]': this instance has no annotations.'
		config.settings.cc.flags:Add("/wd28253")		-- disable 'Inconsistent annotation for 'strcpy''
		config.settings.cc.flags:Add("/wd28252")		-- disable 'Inconsistent annotation for 'strcpy''
		config.settings.lib.flags:Add("/ignore:4221")	-- disable 'no public symbols found'
	end
end
