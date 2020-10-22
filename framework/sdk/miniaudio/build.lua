function Unit:Init()
	self:DefaultInit()
	self.static_library = false
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if platform == "linux" then
		settings.link.libs:Add("dl")
	end	
end