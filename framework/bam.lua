if ModuleFilename() then
	local ep = PathDir(ModuleFilename())
	Import(PathJoin(ep, "build/system/build.lua"))
else
	Import("build/system/build.lua")
end

AddConfig("debug", "build/configs/debug.lua")
AddConfig("release", "build/configs/release.lua")

AddTarget("win32", "build/targets/win32.lua")
AddTarget("android", "build/targets/android.lua")
