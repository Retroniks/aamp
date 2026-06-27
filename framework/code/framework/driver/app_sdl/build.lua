Unit:Using("../../app")
Unit:Using("../../graphics/gpu")
Unit:Using("../../../../sdk/SDL3")

BuildSystem:AddOption("subsystem:console") -- Use console subsystem on Windows even for windowed applications

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_SDL=1")

	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		if BuildSystem:HasOption("subsystem:console") then
			settings.link.flags:Add("/subsystem:console")
		else
			settings.link.flags:Add("/subsystem:windows")
		end
	end
end