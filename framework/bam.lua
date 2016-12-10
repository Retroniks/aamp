Import(PathJoin(PathDir(ModuleFilename()), "buildsystem/buildsystem.lua"))

AddConfig("debug", 			"buildsystem/config/config_debug.lua")
AddConfig("analyze",		"buildsystem/config/config_analyze.lua")
AddConfig("optimized", 		"buildsystem/config/config_optimized.lua")
AddConfig("profile", 		"buildsystem/config/config_profile.lua")
AddConfig("release", 		"buildsystem/config/config_release.lua")

AddTarget("win32",			"buildsystem/target/target_win32.lua")
AddTarget("win64",			"buildsystem/target/target_win64.lua")
AddTarget("unix",			"buildsystem/target/target_unix.lua")
