import sys
import platform
import subprocess

def IsClangInstalled():
    try:
        result = subprocess.run(["clang", "--version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return result.returncode == 0
    except FileNotFoundError:
        return False

def IsGCCInstalled():
    try:
        result = subprocess.run(["gcc", "--version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return result.returncode == 0
    except FileNotFoundError:
        return False

def Run(arguments):
	process = subprocess.Popen(arguments)
	process.wait()
	if process.returncode != 0:
		sys.exit(process.returncode)

configs = ["debug", "optimized", "release"]
executables = ["unittester_d", "unittester_o", "unittester"]
executable_args = ["--no-colors"] + sys.argv[1:]

if platform.system() == "Windows":
	# Windows
	Run(["../tools/bam", "target=win", "config=" + ",".join(configs)])
	for executable in executables:
		Run([".workspace/" + executable] + executable_args)
else:
	# Clang
	if IsClangInstalled():
		Run(["bam", "target=nix-clang", "config=" + ",".join(configs)])
		for executable in executables:
			Run([".workspace/" + executable] + executable_args)

	# GCC
	if IsGCCInstalled():
		Run(["bam", "target=nix-gcc", "config=" + ",".join(configs)])
		for executable in executables:
			Run([".workspace/" + executable] + executable_args)