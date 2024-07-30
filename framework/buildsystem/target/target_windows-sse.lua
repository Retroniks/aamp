ImportTarget("target_windows.lua")

function Target.Execute()
	target.settings.config_ext = "-sse"
	target.settings.cc.flags:Add("/arch:SSE2")
end