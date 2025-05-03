ImportTarget("target_nix.lua")

function Target:Execute()
	SetDriversGCCMod(self.settings)

	self.settings.cc.defines:Add("F_COMPILER_GCC=1")
	self.settings.link.flags:Add("-lstdc++")
end	