ImportConfig("preset_sanitize_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/fsanitize=address")				-- detects memory errors such as out-of-bounds accesses, use-after-free, and memory leaks
		self.settings.cc.flags:Add("/wd6255")							-- disable "_alloca indicates failure by raising a stack overflow exception"
	elseif self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-fsanitize=address")				-- detects memory errors such as out-of-bounds accesses, use-after-free, and memory leaks
		self.settings.cc.flags:Add("-fsanitize=leak")					-- detects memory leaks
	else
		error("unsupported compiler")
	end
end