-- -----------------------------------------------------------------
-- Function:	DisableWarnings
-- Description: These warnings are explicitly ignored or considered
--				false positives when it comes to static analysis
-- -----------------------------------------------------------------
local function DisableWarnings(settings)
	if settings.compiler == "cl" or settings.compiler == "clang-cl"then
		settings.cc.flags:Add("/wd4201")								-- disable "nonstandard extension used: nameless struct/union"
		settings.cc.flags:Add("/wd4702")								-- disable "unreachable code"
		settings.cc.flags:Add("/wd6255")								-- disable "`_alloca` indicates failure by raising a stack overflow exception"
		settings.cc.flags:Add("/wd4324")								-- disable "structure was padded due to alignment specifier"
	end

	if settings.compiler == "clang" or settings.compiler == "clang-cl" then
		settings.cc.flags:Add("-Wno-switch")							-- disable "enumeration value not handled in switch"
		settings.cc.flags:Add("-Wno-assume")							-- disable "the argument to '__builtin_assume' has side effects that will be discarded"
		settings.cc.flags:Add("-Wno-logical-op-parentheses")			-- disable "'&&' within '||'"
	elseif settings.compiler == "gcc" then
		settings.cc.flags:Add("-Wno-switch")							-- disable "enumeration value not handled in switch"
		settings.cc.flags:Add("-Wno-sign-compare")						-- disable "comparison of integer expressions of different signedness"
		settings.cc.flags:Add("-Wno-parentheses")						-- disable "suggest parentheses around '&&' within '||'"
		settings.cc.flags:Add("-Wno-array-bounds")						-- disable false positive in constexpr XXH3 dispatch
		settings.cc.flags:Add("-Wno-maybe-uninitialized")				-- disable false positive in constexpr FHashKey literals
		settings.link.flags:Add("-Wno-free-nonheap-object")				-- disable "'free' called on unallocated object" (looks like a false positive with GCC 15.1.1 and LTO in ArchLinux 2025-07-06)
	end
end

-- -----------------------------------------------------------------
-- Function:	DisableWarningsInDevelopmentDebug
-- Description: These warnings can be annoying when commenting out
--				code in debugging purposes so disable them in debug configs
-- -----------------------------------------------------------------
function DisableWarningsInDevelopmentDebug(settings)
	if settings.compiler == "cl" then
		settings.cc.flags:Add("/wd4100")								-- disable "unreferenced parameter" in dev
		settings.cc.flags:Add("/wd4189")								-- disable "local variable is initialized but not referenced" in dev
	else
		settings.cc.flags:Add("-Wno-unused-variable")					-- disable "unused variable" in dev
		settings.cc.flags:Add("-Wno-unused-parameter")					-- disable "unused parameter" in dev
	end
end

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags_c:Add("/std:c17")						-- C standard
		self.settings.cc.flags_cxx:Add("/std:c++20")					-- C++ standard
		self.settings.cc.flags:Add("/permissive-")						-- standards conformance
		self.settings.cc.flags:Add("/EHs-c-")							-- disable exceptions
		self.settings.cc.flags:Add("/GA")								-- optimize for windows
		self.settings.cc.flags:Add("/W4")								-- warning level
		self.settings.cc.flags:Add("/WX")								-- warnings as errors
		self.settings.link.flags:Add("/WX")								-- warnings as errors
		self.settings.cc.defines:Add("_HAS_EXCEPTIONS=0")				-- disable exceptions in standard library
	else
		self.settings.cc.flags_c:Add("-std=c17")						-- C standard
		self.settings.cc.flags_cxx:Add("-std=c++20")					-- C++ standard
		self.settings.cc.flags_cxx:Add("-fno-exceptions")				-- disable exceptions

		self.settings.cc.flags:Add("-ansi")								-- standards conformance
		self.settings.cc.flags:Add("-Wall")								-- all warnings
		self.settings.cc.flags:Add("-Werror")							-- warnings as errors
	end

	DisableWarnings(self.settings)
end
