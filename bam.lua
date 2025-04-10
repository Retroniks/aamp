Import("framework/bam.lua")

local unit_aamp_gui = BuildSystem:AddUnit("source/code/gui")
local unit_aamp_cli = BuildSystem:AddUnit("source/code/cli")

BuildSystem:AddProject("aamp-gui", "source/code", {}, unit_aamp_gui, true)
BuildSystem:AddProject("aamp-cli", "source/code", {}, unit_aamp_cli, false)

BuildSystem:Run()