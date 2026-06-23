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
BuildSystem:AddConfig("sanitize", "buildsystem/config/config_sanitize.lua")

if family == "unix" then
	BuildSystem:AddConfig("sanitize-memory", "buildsystem/config/config_sanitize_memory.lua")
	BuildSystem:AddConfig("sanitize-thread", "buildsystem/config/config_sanitize_thread.lua")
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

BuildSystem:AddProject("framework/framework", "", { "AGENTS.md" }, nil, false)
BuildSystem:AddProject("framework/tests/testbuild", "tests/testbuild", {}, unit_testbuild, false)
BuildSystem:AddProject("framework/tests/benchmark", "tests/benchmark", {}, unit_benchmark, false)
BuildSystem:AddProject("framework/tests/telnet", "tests/telnet", {}, unit_telnet, false)
BuildSystem:AddProject("framework/tests/testbed", "tests/testbed", {}, unit_testbed, false)
BuildSystem:AddProject("framework/tests/unittest", "tests/unittest", {}, unit_unittest, false)