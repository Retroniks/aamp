Import("buildsystem/buildsystem.lua")

-- Add targets
if family == "windows" then
	BuildSystem:AddTarget("win", "buildsystem/target/target_windows.lua", true)
elseif family == "unix" then
	BuildSystem:AddTarget("nix-clang", "buildsystem/target/target_nix-clang.lua", true)
	BuildSystem:AddTarget("nix-gcc", "buildsystem/target/target_nix-gcc.lua", false)
else
	error("unsupported operating system '" .. family .. "'")
end

-- Add configs
BuildSystem:AddConfig("debug", "buildsystem/config/config_debug.lua")
BuildSystem:AddConfig("analyze", "buildsystem/config/config_analyze.lua")
BuildSystem:AddConfig("optimized", "buildsystem/config/config_optimized.lua")
BuildSystem:AddConfig("profile", "buildsystem/config/config_profile.lua")
BuildSystem:AddConfig("release", "buildsystem/config/config_release.lua")

-- Add unittest
local unittest = BuildSystem:AddUnit("unittest")

-- Add project and set unittest as target unit
BuildSystem:AddProject("framework", ".", {}, unittest, false)