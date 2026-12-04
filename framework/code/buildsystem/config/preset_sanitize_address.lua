ImportConfig("preset_sanitize_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_SANITIZE_ADDRESS=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/fsanitize=address")				-- detects memory errors such as out-of-bounds accesses, use-after-free and memory leaks
	elseif self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/fsanitize=address")				-- detects memory errors such as out-of-bounds accesses, use-after-free and memory leaks
		self.settings.link.libs:Add("clang_rt.asan_dynamic-x86_64")
		self.settings.link.libs:Add("clang_rt.asan_dynamic_runtime_thunk-x86_64")
	elseif self.settings.compiler == "clang" or self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-fsanitize=address")				-- detects memory errors such as out-of-bounds accesses, use-after-free and memory leaks
		self.settings.cc.flags:Add("-fsanitize=leak")					-- detects memory leaks
	else
		error("unsupported compiler")
	end
end