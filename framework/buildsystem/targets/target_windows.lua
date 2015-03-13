local function Stringify(x)
	return '"' .. x .. '"'
end

function ExecuteWindowsTarget(target, x86_64)
	SetDriversCLMod(target.settings)

	local systemroot = os.getenv("SystemRoot")
	local vscomntools = os.getenv("VS120COMNTOOLS")
	local vcpath = "%VS120COMNTOOLS%/../../vc/"
	local toolchain = vcpath

	local modified_path = string.format("PATH=%s/System32/;%s/SysWow64;%s../../VC/bin/;%s../ide;%sbin;%s;%s../../;", systemroot, systemroot, vscomntools, vscomntools, vscomntools, vscomntools, vscomntools);
	ModifyEnv(modified_path)

	if x86_64 then
		toolchain = toolchain .. "bin/amd64/"
	else
		toolchain = toolchain .. "bin/"
	end

	target.settings.cc.exe_c	= Stringify( toolchain .. "cl" )
	target.settings.cc.exe_cxx	= Stringify( toolchain .. "cl" )
	target.settings.link.exe 	= Stringify( toolchain .. "link" )
	target.settings.lib.exe 	= Stringify( toolchain .. "lib" )

	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS=1")
	target.settings.cc.defines:Add("F_COMPILER_CL=1")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE=1")
	target.settings.cc.defines:Add("_HAS_ITERATOR_DEBUGGING=0")

	target.settings.link.libs:Add("user32")
	target.settings.link.libs:Add("dbghelp")

	if x86_64 then
		target.settings.link.libpath:Add(vcpath .. "lib/amd64")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/8.0/Lib/win8/um/x64")
	else
		target.settings.link.libpath:Add(vcpath .. "lib")
		target.settings.link.libpath:Add("%ProgramFiles(x86)%/Windows Kits/8.0/Lib/win8/um/x86")
	end

	target.settings.cc.includes:Add(vcpath .. "include")
	target.settings.cc.includes:Add("%ProgramFiles(x86)%/Windows Kits/8.0/Include/um")
	target.settings.cc.includes:Add("%ProgramFiles(x86)%/Windows Kits/8.0/Include/shared")

	if x86_64 then
		rawset(target.settings, "target_64bit", true)
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_ARCH_X86_64=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_64BIT=1")
	else
		rawset(target.settings, "target_64bit", false)
		target.settings.config_ext = "32"
		target.settings.cc.flags:Add("/arch:SSE2")	-- SSE required for fast int-float conversions
		target.settings.cc.defines:Add("F_CPU_ARCH_X86=1")
		target.settings.cc.defines:Add("F_CPU_FEATURE_32BIT=1")
	end
end
