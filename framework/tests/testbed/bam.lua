Import(PathJoin(_bam_path, "../../bam.lua"))

PreferFrameworkPlatformLib("c++11")

AddUnit("../testbed")

BuildUnits()
