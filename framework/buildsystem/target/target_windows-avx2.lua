ImportTarget("target_windows.lua")

function Target.Execute()
	--target.settings.config_ext = "-avx2"
	target.settings.cc.flags:Add("/arch:AVX2")
end