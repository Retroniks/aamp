Import("framework/bam.lua")

local unit_aamp_gui = BuildSystem:AddUnit("source/code/gui")
local unit_aamp_cli = BuildSystem:AddUnit("source/code/cli")

BuildSystem:AddProject("aamp-common", "source/code/common", {}, nil, false)
BuildSystem:AddProject("aamp-cli", "source/code/cli", {}, unit_aamp_cli, false)
BuildSystem:AddProject("aamp-shaders", "source/code/shaders", {"*.fshader"}, nil, false)
BuildSystem:AddProject("aamp", "source/code/gui", {}, unit_aamp_gui, true)

BuildSystem:Run()