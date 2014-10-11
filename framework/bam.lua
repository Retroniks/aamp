local framework_platformlib = "sdl"

function PreferFrameworkPlatformLib(lib)
	framework_platformlib = lib
end

function IsPreferredFrameworkPlatformLib(lib)
	return lib == framework_platformlib
end

Import(PathJoin(PathDir(ModuleFilename()), "buildsys/system/buildsystem.lua"))

AddConfig("debug", 			"buildsys/configs/config_debug.lua")
AddConfig("analyze",		"buildsys/configs/config_analyze.lua")
AddConfig("development", 	"buildsys/configs/config_development.lua")
AddConfig("profile", 		"buildsys/configs/config_profile.lua")
AddConfig("release", 		"buildsys/configs/config_release.lua")

AddTarget("win32",			"buildsys/targets/target_win32.lua")
AddTarget("win64",			"buildsys/targets/target_win64.lua")
AddTarget("linux",			"buildsys/targets/target_linux.lua")
