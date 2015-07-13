SettingUtil = {}
SettingUtil.DisableWarnings = function(settings)
	if settings.compiler == "cl" then
		settings.cc.flags:Remove("/analyze")
		settings.cc.flags:Remove("/W1")
		settings.cc.flags:Remove("/W2")
		settings.cc.flags:Remove("/W3")
		settings.cc.flags:Add("/w")
	else
		settings.cc.flags:Add("-w")
	end
end

-- -----------------------------------------------------------------
-- Function:	SplitString
-- Description: N/A
-- -----------------------------------------------------------------
function SplitString(s, delimiter)
    result = {};
    for match in (s..delimiter):gmatch("(.-)"..delimiter) do
        table.insert(result, match);
    end
    return result;
end