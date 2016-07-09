Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return target.name == "win32" or target.name == "win64"
end