ImportTarget("toolchain_msvc.lua")

Target:AddDriver("../../consoleapp", "../../driver/base_std")
Target:AddDriver("../../consoleapp", "../../driver/consoleapp_win")

Target:AddDriver("../../app", "../../driver/base_sdl")
Target:AddDriver("../../app", "../../driver/app_sdl")
Target:AddDriver("../../app", "../../driver/app_win")

Target:AddDriver("../../graphics/gpu", "../../driver/gpu_sdl")
Target:AddDriver("../../graphics/gpu", "../../driver/gpu_opengl")
Target:AddDriver("../../graphics/gpu", "../../driver/gpu_vulkan")

-- -----------------------------------------------------------------
-- Function:	Target:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Target:Execute()
end