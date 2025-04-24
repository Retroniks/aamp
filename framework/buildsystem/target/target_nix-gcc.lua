ImportTarget("target_nix.lua")

function Target.Execute()
	SetDriversGCCMod(target.settings)

	target.settings.cc.defines:Add("F_COMPILER_GCC=1")
	target.settings.link.flags:Add("-lstdc++")
end	