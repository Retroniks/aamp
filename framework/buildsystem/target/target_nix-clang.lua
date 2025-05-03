ImportTarget("target_nix.lua")

function Target:Execute()
	SetDriversClangMod(self.settings)

	self.settings.cc.defines:Add("F_COMPILER_CLANG=1")
	self.settings.cc.flags:Add("-Wno-logical-op-parentheses")
end	