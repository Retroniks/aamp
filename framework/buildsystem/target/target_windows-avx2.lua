ImportTarget("target_windows.lua")

function Target:Execute()
	--self.settings.config_ext = "-avx2"
	self.settings.cc.flags:Add("/arch:AVX2")
end