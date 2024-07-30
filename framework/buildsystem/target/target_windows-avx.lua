ImportTarget("target_windows.lua")

function Target.Execute()
	target.settings.config_ext = "-avx"
	target.settings.cc.flags:Add("/arch:AVX")
end