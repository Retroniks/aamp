import sys
import platform
import subprocess

def Run(Arguments):
	Process = subprocess.Popen(Arguments)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

configs = "debug,optimized,release"
extra_args = sys.argv[1:]

if platform.system() == "Windows":
	# Windows
	Run(["../tools/bam", "target=win", "config=" + configs])
	Run([".workspace/unittester_d"] + extra_args)
	Run([".workspace/unittester_o"] + extra_args)
	Run([".workspace/unittester"] + extra_args)
else:
	# Clang
	Run(["bam", "target=nix-clang", "config=" + configs])
	Run([".workspace/unittester_d"] + extra_args)
	Run([".workspace/unittester_o"] + extra_args)
	Run([".workspace/unittester"] + extra_args)
	# GCC
	Run(["bam", "target=nix-gcc", "config=" + configs])
	Run([".workspace/unittester_d"] + extra_args)
	Run([".workspace/unittester_o"] + extra_args)
	Run([".workspace/unittester"] + extra_args)