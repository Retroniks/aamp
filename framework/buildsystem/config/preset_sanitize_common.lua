ImportConfig("preset_common.lua")

local ignorelist_pathname = PathJoin(PathUtil.GetScriptPath(), "sanitize_ignorelist.txt")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-fno-omit-frame-pointer")			-- disable frame-pointer omission
		self.settings.cc.flags:Add("-fsanitize-ignorelist=" .. ignorelist_pathname) -- symbol ignore list
		self.settings.cc.flags:Add("-fno-sanitize-recover=all")			-- exit on first error

		self.settings.source_dependencies:Add(ignorelist_pathname)
	end
end