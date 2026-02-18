Import("buildsystem/buildsystem.lua")

-- ----------------------------------------------------------------
-- Add targets
-- ----------------------------------------------------------------
if family == "windows" then
	BuildSystem:AddTarget("win", "buildsystem/target/target_windows.lua", "", true)
	BuildSystem:AddTarget("win-clang", "buildsystem/target/target_windows.lua", "compiler:clang-cl", false)
elseif family == "unix" then
	BuildSystem:AddTarget("nix", "buildsystem/target/target_nix.lua", "", true)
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
	BuildSystem:AddConfig("debug-sanitize", "buildsystem/config/config_debug_sanitize.lua")
	BuildSystem:AddConfig("debug-sanitize-memory", "buildsystem/config/config_debug_sanitize_memory.lua")
	BuildSystem:AddConfig("debug-sanitize-thread", "buildsystem/config/config_debug_sanitize_thread.lua")
end

BuildSystem:AddConfig("optimized", "buildsystem/config/config_optimized.lua")
BuildSystem:AddConfig("release", "buildsystem/config/config_release.lua")
--BuildSystem:AddConfig("profile", "buildsystem/config/config_profile.lua")

-- ----------------------------------------------------------------
-- Add projects
-- ----------------------------------------------------------------
local unit_testbuild = BuildSystem:AddUnit("tests/testbuild")
local unit_benchmark = BuildSystem:AddUnit("tests/benchmark")
local unit_telnet = BuildSystem:AddUnit("tests/telnet")
local unit_testbed = BuildSystem:AddUnit("tests/testbed")
local unit_unittest = BuildSystem:AddUnit("tests/unittest")

BuildSystem:AddProject("framework", "", {}, nil, false)
BuildSystem:AddProject("tests/testbuild", "tests/testbuild", {}, unit_testbuild, false)
BuildSystem:AddProject("tests/benchmark", "tests/benchmark", {}, unit_benchmark, false)
BuildSystem:AddProject("tests/telnet", "tests/telnet", {}, unit_telnet, false)
BuildSystem:AddProject("tests/testbed", "tests/testbed", {}, unit_testbed, false)
BuildSystem:AddProject("tests/unittest", "tests/unittest", {}, unit_unittest, false)
