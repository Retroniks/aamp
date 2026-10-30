ImportConfig("preset_sanitize_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.cc.defines:Add("F_SANITIZE_THREAD=1")
		self.settings.cc.flags:Add("-fsanitize=thread")					-- detects data races in multi-threaded code
	else
		error("unsupported compiler")
	end
end