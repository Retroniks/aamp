Import("../../bam.lua")

PreferFrameworkPlatformLib("c++11")

AddUnit("../testbed")

BuildUnits()
