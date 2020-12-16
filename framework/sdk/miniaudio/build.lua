function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("MA_NO_WEBAUDIO")
	settings.cc.defines:Add("MA_NO_WINMM")
	settings.cc.defines:Add("MA_NO_JACK")
	settings.cc.defines:Add("MA_NO_NULL")
	settings.cc.defines:Add("MA_NO_CUSTOM")

	if platform == "linux" then
		settings.link.libs:Add("dl")
	end	
end