local framework_platformlib = "sdl"

function PreferFrameworkPlatformLib(lib)
	framework_platformlib = lib
end

function IsPreferredFrameworkPlatformLib(lib)
	return lib == framework_platformlib
end

Import(PathJoin(PathDir(ModuleFilename()), "buildsystem/buildsystem.lua"))

AddConfig("debug", 			"buildsystem/configs/config_debug.lua")
AddConfig("analyze",		"buildsystem/configs/config_analyze.lua")
AddConfig("development", 	"buildsystem/configs/config_development.lua")
AddConfig("profile", 		"buildsystem/configs/config_profile.lua")
AddConfig("release", 		"buildsystem/configs/config_release.lua")

AddTarget("win32",			"buildsystem/targets/target_win32.lua")
AddTarget("win64",			"buildsystem/targets/target_win64.lua")
AddTarget("linux",			"buildsystem/targets/target_linux.lua")
