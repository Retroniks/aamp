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
	Import(PathJoin(ModulePath(), filename))
	table.insert(ConfigHooks, Config)
	table.insert(ConfigNames, filename)
	Config = temp_config
end

-- -----------------------------------------------------------------
-- Function:	AddConfig
-- Description: N/A
-- -----------------------------------------------------------------
function AddConfig(name, filename)
	Config = {}
	ConfigHooks = {}
	ConfigNames = {}

	ImportConfig(filename)

	BuildSystem.configs[name] = {}
	BuildSystem.configs[name].filename = filename
	BuildSystem.configs[name].name = name
	BuildSystem.configs[name].hooks = ConfigHooks

	Config = {}
	ConfigHooks = {}
	ConfigNames = {}
end