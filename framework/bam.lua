Import("buildsystem/buildsystem.lua")

-- ----------------------------------------------------------------
-- Add targets
-- ----------------------------------------------------------------
if family == "windows" then
	BuildSystem:AddTarget("win", "buildsystem/target/target_windows.lua", true)
elseif family == "unix" then
	BuildSystem:AddTarget("nix", "buildsystem/target/target_nix.lua", true)
else
	error("unsupported operating system '" .. family .. "'")
end

-- ----------------------------------------------------------------
-- Add configs
-- ----------------------------------------------------------------
BuildSystem:AddConfig("debug", "buildsystem/config/config_debug.lua")
BuildSystem:AddConfig("debug-analyze", "buildsystem/config/config_debug_analyze.lua")
BuildSystem:AddConfig("debug-optimized", "buildsystem/config/config_debug_optimized.lua")

if family == "unix" then
	BuildSystem:AddConfig("debug-sanitize-address", "buildsystem/config/config_debug_sanitize_address.lua")
	BuildSystem:AddConfig("debug-sanitize-memory", "buildsystem/config/config_debug_sanitize_memory.lua")
	BuildSystem:AddConfig("debug-sanitize-thread", "buildsystem/config/config_debug_sanitize_thread.lua")
	BuildSystem:AddConfig("debug-sanitize-undefined", "buildsystem/config/config_debug_sanitize_undefined.lua")
end

BuildSystem:AddConfig("optimized", "buildsystem/config/config_optimized.lua")
BuildSystem:AddConfig("release", "buildsystem/config/config_release.lua")
--BuildSystem:AddConfig("profile", "buildsystem/config/config_profile.lua")

-- ----------------------------------------------------------------
-- Add unittest unit
-- ----------------------------------------------------------------
local unittest = BuildSystem:AddUnit("unittest")

-- ----------------------------------------------------------------
-- Add project and set unittest as target unit
-- ----------------------------------------------------------------
BuildSystem:AddProject("framework", "", {}, unittest, false)