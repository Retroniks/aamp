ImportConfig("preset_release.lua")

function Config:Execute()
	self.settings.cc.defines:Add("F_RELEASE=1")
end