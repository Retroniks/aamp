Import(PathJoin(PathDir(ModuleFilename()), "build/system/buildsystem.lua"))

AddConfig("debug", "build/configs/debug.lua")
AddConfig("release", "build/configs/release.lua")

AddTarget("win32", "build/targets/win32.lua")
AddTarget("android", "build/targets/android.lua")
