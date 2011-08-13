if ModuleFilename() then
	local ep = PathDir(ModuleFilename())
	Import(PathJoin(ep, "build/system/build.lua"))
else
	Import("build/system/build.lua")
end

-- configurations 
AddConfig("debug", "build/configs/release.lua")
--AddConfig("release", "build/configs/release.lua")

-- targets
AddTarget("win32", "build/targets/win32.lua")

-- units
--AddUnit("audio")

if not ModuleFilename() then
	Init()
	Build()
end
