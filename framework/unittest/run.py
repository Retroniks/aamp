import sys
import platform
import subprocess

def Run(Arguments):
	Process = subprocess.Popen(Arguments)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

configs = ["debug", "optimized", "release"]
executables = ["unittester_d", "unittester_o", "unittester"]
extra_args = sys.argv[1:]

if platform.system() == "Windows":
	# Windows
	Run(["../tools/bam", "target=win", "config=" + ",".join(configs)])
	for executable in executables:
		Run([".workspace/" + executable] + extra_args)
else:
	# Clang
	Run(["bam", "target=nix-clang", "config=" + ",".join(configs)])
	for executable in executables:
		Run([".workspace/" + executable] + extra_args)
	# GCC
	Run(["bam", "target=nix-gcc", "config=" + ",".join(configs)])
	for executable in executables:
		Run([".workspace/" + executable] + extra_args)