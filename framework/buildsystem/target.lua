-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = {}
	Import(filename)
	table.insert(TargetArray, Target)
	Target = temp_target
end

-- -----------------------------------------------------------------
-- Function:	AddTarget
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddTarget(name, filename, options, default)
	for _, target in pairs(self.targets) do
		assert(name ~= target.name, "target name already exists")
		if default then
			assert(target.default == false, "only one target can be the default")
		end
	end

	Target = {}
	TargetArray = {}

	ImportTarget(filename)

	local target = {
		name = name,
		hooks = TargetArray,
		default = default,
		settings = {},
		enabled_options = self:ParseOptionString(options),

		HasOption = function(self, option)
			return BuildSystem:HasOption(option) or self.enabled_options[option] == true
		end,

		GetEnabledOptionsString = function(self)
			local all = BuildSystem.enabled_options
			for option,_ in pairs(self.enabled_options) do
				all[option] = true
			end
			return table.concat(table.keys(all), ",")
		end
	}
	TableLock(target)

	self.targets[name] = target
	table.insert(self.target_names, name) -- just to preserve order

	Target = nil
	TargetArray = nil
end