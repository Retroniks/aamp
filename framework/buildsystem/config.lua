Config = {}
ConfigHooks = {}
ConfigNames = {}

-- -----------------------------------------------------------------
-- Function:	ImportConfig
-- Description: N/A
-- -----------------------------------------------------------------
function ImportConfig(filename)
	-- Check for duplicate include
	if table.contains(ConfigNames, filename) then
		return
	end

	local temp_config = Config
	Config = {}
	Import(filename)
	table.insert(ConfigHooks, Config)
	table.insert(ConfigNames, filename)
	Config = temp_config
end

-- -----------------------------------------------------------------
-- Function:	AddConfig
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddConfig(name, filename)
	Config = {}
	ConfigHooks = {}
	ConfigNames = {}

	local config = {
		name = name,
		hooks = ConfigHooks,
		output_directory = "",
		settings = {}
	}

	TableLock(config)
	ImportConfig(filename)

	self.configs[name] = config
	table.insert(self.config_names, name) -- just to preserve order

	Config = {}
	ConfigHooks = {}
	ConfigNames = {}
end