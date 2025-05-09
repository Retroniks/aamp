Target = {}
TargetHooks = {}

-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = {}
	Import(filename)
	table.insert(TargetHooks, Target)
	Target = temp_target
end

-- -----------------------------------------------------------------
-- Function:	AddTarget
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddTarget(name, filename, default)
	for _, target in pairs(self.targets) do
		assert(name ~= target.name, "Target name already exists")
		if default then
			assert(target.default == false, "Only one target can be the default")
		end
	end

	Target = {}
	TargetHooks = {}

	local target = {
		name = name,
		hooks = TargetHooks,
		default = default,
		settings = {}
	}

	TableLock(target)
	ImportTarget(filename)

	self.targets[name] = target
	table.insert(self.target_names, name) -- just to preserve order

	Target = {}
	TargetHooks = {}
end