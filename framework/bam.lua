PlatformLib = {
	SDL = 0;
	GLFW = 1;
}

local framework_platformlib = PlatformLib.SDL

function PreferFrameworkPlatformLib(lib)
	framework_platformlib = lib
end

function IsPreferredFrameworkPlatformLib(lib)
	return lib == framework_platformlib
end

Import(PathJoin(PathDir(ModuleFilename()), "build/system/buildsystem.lua"))

AddConfig("debug", "build/configs/config_debug.lua")
--AddConfig("profile", "build/configs/config_profile.lua")
AddConfig("analyze", "build/configs/config_analyze.lua")
AddConfig("development", "build/configs/config_development.lua")
AddConfig("release", "build/configs/config_release.lua")

AddTarget("win32", "build/targets/target_win32.lua")
AddTarget("win64", "build/targets/target_win64.lua")
AddTarget("linux", "build/targets/target_linux.lua")
--AddTarget("android", "build/targets/target_android.lua")