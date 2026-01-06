Unit:Using("../sdk/tlsf")
Unit:Using("../sdk/miniz")

if family == "windows" then
	Unit:Using("../driver/base_win")
else
	Unit:Using("../driver/base_posix")
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_MATH_SIMD")
end