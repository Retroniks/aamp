import sys
import platform
import subprocess

def Run(Arguments):
	Process = subprocess.Popen(Arguments)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

if platform.system() == "Windows":
	# Windows
	Run(["tools/bam", "target=windows", "config=debug,release", "-s", "unittest/bam.lua"])
	Run(["unittest/workspace/unittester_d", "--no-colors"])
	Run(["unittest/workspace/unittester", "--no-colors"])
else:
	# Clang
	Run(["bam", "target=nix", "config=debug,release", "compiler=clang", "-s", "unittest/bam.lua"])
	Run(["unittest/workspace/unittester_d", "--no-colors"])
	Run(["unittest/workspace/unittester", "--no-colors"])
	# GCC
	Run(["bam", "target=nix", "config=debug,release", "compiler=gcc", "-s", "unittest/bam.lua"])
	Run(["unittest/workspace/unittester_d", "--no-colors"])
	Run(["unittest/workspace/unittester", "--no-colors"])