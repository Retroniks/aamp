Import("framework/bam.lua")

local unit_aamp_gui = AddUnit("source/code/gui")
local unit_aamp_cli = AddUnit("source/code/cli")

AddProject("aamp-gui", "source/code", {}, unit_aamp_gui, true)
AddProject("aamp-cli", "source/code", {}, unit_aamp_cli, false)

RunBuildSystem()