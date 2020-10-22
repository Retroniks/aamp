function Unit:Init()
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if platform == "linux" then
		settings.link.libs:Add("dl")
	end	
end