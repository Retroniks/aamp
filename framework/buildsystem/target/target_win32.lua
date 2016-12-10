Import("target_windows.lua")

function Target.Execute()
	ExecuteWindowsTarget(target, false)
end
