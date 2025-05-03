ImportTarget("target_windows.lua")

function Target:Execute()
	self.settings.config_ext = "-avx"
	self.settings.cc.flags:Add("/arch:AVX")
end