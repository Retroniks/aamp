Import("../bam.lua")

-- testbed and unittest already added in main bam.lua

local unit_benchmark = BuildSystem:AddUnit("benchmark")
BuildSystem:AddProject("tests/benchmark", "benchmark", {}, unit_benchmark, false)
BuildSystem:SetWorkspaceName("tests")

BuildSystem:Run()