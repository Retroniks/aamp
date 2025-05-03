function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags_cxx:Add("/std:c++20")	-- C++ standard
		self.settings.cc.flags:Add("/permissive-")	-- Standards conformance
		self.settings.cc.flags:Add("/Oi")				-- enable intrinsic
		self.settings.cc.flags:Add("/W4")				-- warning level
		self.settings.cc.flags:Add("/WX")				-- warnings as errors
		self.settings.cc.flags:Add("/GF")				-- enable string pooling
		self.settings.cc.flags:Add("/GA")				-- optimize for windows
		self.settings.cc.flags:Add("/EHs-c-")			-- disable exceptions
		self.settings.cc.flags:Add("/fp:fast")		-- fast floating point

		self.settings.cc.flags:Add("/wd4018")			-- disable "signed/unsigned mismatch"
		self.settings.cc.flags:Add("/wd4201")			-- disable "nonstandard extension used: nameless struct/union"
		self.settings.cc.flags:Add("/wd4702")			-- disable "unreachable code"
	else
		self.settings.cc.flags_cxx:Add("-std=c++20")
		self.settings.cc.flags_cxx:Add("-fno-exceptions")
		self.settings.cc.flags:Add("-ansi")
		self.settings.cc.flags:Add("-Wall")
		self.settings.cc.flags:Add("-Werror")

		self.settings.cc.flags:Add("-Wno-switch");

		if self.settings.compiler == "clang" then
			self.settings.cc.flags:Add("-Wno-logical-op-parentheses")
			self.settings.cc.flags:Add("-Wno-assume")
		elseif self.settings.compiler == "gcc" then
			self.settings.cc.flags:Add("-Wno-sign-compare")
			self.settings.cc.flags:Add("-Wno-parentheses")
		end
	end
end