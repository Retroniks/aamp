Unit:Using("../../input")

function Unit:IncludeInBuild(settings)
	return family ~= "windows"
end