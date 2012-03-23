function Config:Execute()
	if config.settings.cc.exe_c == "cl" then
		config.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		config.settings.cc.flags:Add("/W3")				-- warning level
		config.settings.cc.flags:Add("/GF")				-- enable string pooling
		config.settings.cc.flags:Add("/GA")				-- optimize for windows
		config.settings.cc.flags:Add("/GR-")			-- disable rtti
		config.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		config.settings.cc.flags:Add("/fp:fast")		-- fast floating point
--		config.settings.cc.flags:Add("/arch:SSE2")		-- SSE required for fast int-float conversions

		config.settings.lib.flags:Add("/ignore:4221")	-- disable 'no public symbols found'

		config.settings.link.flags:Add("/ignore:4221")	-- disable 'no public symbols found'
		config.settings.link.libs:Add("ole32")
		config.settings.link.libs:Add("gdi32")
		config.settings.link.libs:Add("user32")
	end
end
