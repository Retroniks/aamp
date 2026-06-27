Unit:Using("../../../sdk/tlsf")
Unit:Using("../../../sdk/miniz")

if family == "windows" then
	Unit:Using("../driver/base_win")
else
	Unit:Using("../driver/base_posix")
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if not table.contains(settings.cc.defines, "F_DEBUG=1") then
		settings.cc.defines:Add("F_WITH_MATH_SIMD")
	end
end