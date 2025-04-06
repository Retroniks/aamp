Projects = {}

-- -----------------------------------------------------------------
-- Function:	AddProject
-- Description: Add project for workspace generation (Visual Studio)
-- Arguments:	name - Name of the project
--				source_path - Path to the source directory
--				user_filters - User file filters, e.g. { "*.cpp", "*.h" }
--				target_unit - Target unit to launch
--				default - If true this project will be the default if only one is supported (VSCode)
-- -----------------------------------------------------------------
function AddProject(name, source_path, user_filters, target_unit, default)
	if target_unit ~= nil then
		target_unit:Init()
	end

	if default == true then
		assert(target_unit ~= nil, "Default project must have a target unit")
		assert(target_unit.executable, "Default project must be an executable")
		assert(GetDefaultProject() == nil, "Only one project can be the default")
	end

	local project = {
		name = name,
		source_path = PathJoin(PathUtil.ModulePath(), source_path),
		user_filters = user_filters,
		target_unit = target_unit,
		default = default
	}

	table.insert(Projects, project)
end

-- -----------------------------------------------------------------
-- Function:	GetDefaultProject
-- Description: N/A
-- -----------------------------------------------------------------
function GetDefaultProject()
	for _,p in ipairs(Projects) do
		if p.default == true then
			return p
		end
	end

	return nil
end