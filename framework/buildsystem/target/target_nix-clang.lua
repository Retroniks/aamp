ImportTarget("target_nix.lua")

function Target.Execute()
	SetDriversClangMod(target.settings)

	target.settings.cc.defines:Add("F_COMPILER_CLANG=1")
	target.settings.cc.flags:Add("-Wno-logical-op-parentheses")
end	