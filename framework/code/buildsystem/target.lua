-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = { drivers = temp_target.drivers, AddDriver = temp_target.AddDriver }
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

	local drivers = {}
	local function AddDriverMethod(self, trigger_rel_path, driver_rel_path)
		local trigger = BuildSystem:AddUnit(trigger_rel_path, true)
		local driver = BuildSystem:AddUnit(driver_rel_path, true)

		if self.drivers[trigger.path] == nil then
			self.drivers[trigger.path] = {}
		end
		if not table.contains(self.drivers[trigger.path], driver.path) then
			table.insert(self.drivers[trigger.path], driver.path)
		end
	end

	Target = { drivers = drivers, AddDriver = AddDriverMethod }
	TargetArray = {}

	ImportTarget(filename)

	local target = {
		name = name,
		hooks = TargetArray,
		drivers = drivers,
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
