-- -----------------------------------------------------------------
-- Function:	ImportConfig
-- Description: N/A
-- -----------------------------------------------------------------
function ImportConfig(filename)
	-- Check for duplicate include
	if ConfigIncluded[filename] then
		return
	end

	local temp_config = Config
	Config = {}
	Import(filename)
	table.insert(ConfigArray, Config)
	ConfigIncluded[filename] = true
	Config = temp_config
end

-- -----------------------------------------------------------------
-- Function:	AddConfig
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddConfig(name, filename)
	Config = {}
	ConfigArray = {}
	ConfigIncluded = {}

	ImportConfig(filename)

	local config = {
		name = name,
		hooks = ConfigArray,
		output_directory = "",
		settings = {}
	}
	TableLock(config)

	self.configs[name] = config
	table.insert(self.config_names, name) -- just to preserve order

	Config = nil
	ConfigArray = nil
	ConfigIncluded = nil
end