ImportTarget("target_windows.lua")

function Target:Execute()
	self.settings.config_ext = "-sse"
	self.settings.cc.flags:Add("/arch:SSE2")
end