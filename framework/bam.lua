Import("buildsystem/buildsystem.lua")

BuildSystem:AddConfig("debug", 			"buildsystem/config/config_debug.lua")
BuildSystem:AddConfig("analyze",		"buildsystem/config/config_analyze.lua")
BuildSystem:AddConfig("optimized", 		"buildsystem/config/config_optimized.lua")
BuildSystem:AddConfig("profile", 		"buildsystem/config/config_profile.lua")
BuildSystem:AddConfig("release", 		"buildsystem/config/config_release.lua")

if family == "windows" then
	BuildSystem:AddTarget("win",		"buildsystem/target/target_windows-avx2.lua")
	--BuildSystem:AddTarget("win-avx",	"buildsystem/target/target_windows-avx.lua")
	--BuildSystem:AddTarget("win-sse",	"buildsystem/target/target_windows-sse.lua")
elseif family == "unix" then
	BuildSystem:AddTarget("nix",		"buildsystem/target/target_nix.lua")
end

BuildSystem:AddProject("framework", ".", {}, nil, false)