Import("buildsystem/buildsystem.lua")

AddConfig("debug", 			"buildsystem/config/config_debug.lua")
AddConfig("analyze",		"buildsystem/config/config_analyze.lua")
AddConfig("optimized", 		"buildsystem/config/config_optimized.lua")
AddConfig("profile", 		"buildsystem/config/config_profile.lua")
AddConfig("release", 		"buildsystem/config/config_release.lua")

if family == "windows" then
	AddTarget("win-avx2",	"buildsystem/target/target_windows-avx2.lua")
	AddTarget("win-avx",	"buildsystem/target/target_windows-avx.lua")
	AddTarget("win-sse",	"buildsystem/target/target_windows-sse.lua")
elseif family == "unix" then
	AddTarget("nix",		"buildsystem/target/target_nix.lua")
end

AddProject("framework", ".", {}, nil, false)