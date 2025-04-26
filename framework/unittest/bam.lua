Import("../../framework/bam.lua")

local unit = BuildSystem:AddUnit(".")

BuildSystem:AddProject("unittest", ".", {}, unit, true)
BuildSystem:Run()