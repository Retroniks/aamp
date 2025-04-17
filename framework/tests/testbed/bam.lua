Import("../../bam.lua")

local unit = BuildSystem:AddUnit(".")

BuildSystem:AddProject("testbed", ".", {}, unit, true)
BuildSystem:Run()