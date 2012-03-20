--AddUnit(PathJoin(buildsystem.framework_path, "sdk/sdl"))

function Target.Execute()
	SetDriversGCCMod(target.settings)

	local ndk = os.getenv("ANDROID_NDK")
	local sysroot = PathJoin(ndk, "platforms/android-9/arch-arm")
	local toolchain = PathJoin(ndk, "toolchains/arm-linux-androideabi-4.4.3/prebuilt/windows/bin/arm-linux-androideabi-")

	target.settings.cc.exe_c	= toolchain .. "gcc --sysroot=" .. sysroot
	target.settings.cc.exe_cxx	= toolchain .. "g++ --sysroot=" .. sysroot
	target.settings.link.exe 	= toolchain .. "g++ --sysroot=" .. sysroot
	target.settings.lib.exe 	= toolchain .. "ar"

	target.settings.cc.includes:Add(PathJoin(ndk, "sources/cxx-stl/gnu-libstdc++/include"))
	target.settings.cc.includes:Add(PathJoin(ndk, "sources/cxx-stl/gnu-libstdc++/libs/armeabi/include"))

	target.settings.cc.flags_cxx:Add("-std=c++0x")
	target.settings.cc.flags_cxx:Add("-fno-rtti")
	target.settings.cc.flags_cxx:Add("-fno-exceptions")
	target.settings.cc.flags:Add("-Wno-psabi")
--	target.settings.cc.flags:Add("-Wfatal-errors")

	target.settings.cc.defines:Add("__STDC_INT64__")
	target.settings.cc.defines:Add("ANDROID")
	target.settings.cc.defines:Add("F_PLATFORM_ANDROID")
	target.settings.cc.defines:Add("F_COMPILER_GCC")
	target.settings.cc.defines:Add("F_CPU_ARM")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_BIG")
end
