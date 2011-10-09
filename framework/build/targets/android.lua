function Target.Execute()
	SetDriversGCC(target.settings)

	target.settings.cc.exe_c	= "arm-eabi-gcc --sysroot=%SYSROOT%"
	target.settings.cc.exe_cxx	= "arm-eabi-g++ --sysroot=%SYSROOT%"
	target.settings.link.exe 	= "arm-eabi-g++ --sysroot=%SYSROOT%"
	target.settings.lib.exe 	= "arm-eabi-ar --sysroot=%SYSROOT%"

	target.settings.cc.includes:Add("%NDK%/sources/cxx-stl/gnu-libstdc++/include")
	target.settings.cc.flags:Add("-std=c++0x")
	
	target.settings.cc.defines:Add("ANDROID")
	target.settings.cc.defines:Add("F_PLATFORM_ANDROID")
	target.settings.cc.defines:Add("F_COMPILER_GCC")
	target.settings.cc.defines:Add("F_CPU_ARM")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_BIG")
end
