Import(PathJoin(PathDir(ModuleFilename()), "build/system/buildsystem.lua"))

AddConfig("debug", "build/configs/config_debug.lua")
AddConfig("release", "build/configs/config_release.lua")

AddTarget("win32", "build/targets/target_win32.lua")
AddTarget("android", "build/targets/target_android.lua")
