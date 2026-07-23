-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = { drivers = temp_target.drivers, driver_groups = temp_target.driver_groups, AddDriver = temp_target.AddDriver }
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
	local driver_groups = {}
	local function AddDriverMethod(self, trigger_rel_path, driver_rel_path, options)
		local trigger = BuildSystem:AddUnit(trigger_rel_path, true)
		local driver = BuildSystem:AddUnit(driver_rel_path, true)

		if self.drivers[trigger.path] == nil then
			self.drivers[trigger.path] = {}
		end
		if not table.contains(self.drivers[trigger.path], driver.path) then
			table.insert(self.drivers[trigger.path], driver.path)
		end

		-- Optional mutually-exclusive driver group, resolved to one member per linked image in ResolveDriverGroups
		if options ~= nil and options.group ~= nil then
			assert(options.key ~= nil, "target driver group '" .. options.group .. "' requires a key: " .. driver.path)
			assert(options.priority ~= nil, "target driver group '" .. options.group .. "' requires a priority: " .. driver.path)

			local existing = self.driver_groups[driver.path]
			assert(existing == nil or (existing.group == options.group and existing.key == options.key and existing.priority == options.priority),
				"target driver registered with conflicting group metadata: " .. driver.path)

			self.driver_groups[driver.path] = { group = options.group, key = options.key, priority = options.priority }
		end
	end

	Target = { drivers = drivers, driver_groups = driver_groups, AddDriver = AddDriverMethod }
	TargetArray = {}

	ImportTarget(filename)

	local target = {
		name = name,
		hooks = TargetArray,
		drivers = drivers,
		driver_groups = driver_groups,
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
