import sys
import platform
import subprocess

def is_clang_installed():
    try:
        result = subprocess.run(["clang", "--version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return result.returncode == 0
    except FileNotFoundError:
        return False

def is_gcc_installed():
    try:
        result = subprocess.run(["gcc", "--version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return result.returncode == 0
    except FileNotFoundError:
        return False

def run(arguments):
	process = subprocess.run(arguments)
	if process.returncode != 0:
		sys.exit(process.returncode)

# Build
configs = ["debug", "analyze", "release"]
executables = ["unittester_d", "unittester"]
executable_args = ["--no-colors"] + sys.argv[1:]

if platform.system() == "Windows":
	# Windows
	run(["../tools/bam", "target=win", "config=" + ",".join(configs)])
	for executable in executables:
		run([".workspace/" + executable] + executable_args)
else:
	# Clang
	if is_clang_installed():
		run(["bam", "target=nix-clang", "config=" + ",".join(configs)])
		for executable in executables:
			run([".workspace/" + executable] + executable_args)

	# GCC
	if is_gcc_installed():
		run(["bam", "target=nix-gcc", "config=" + ",".join(configs)])
		for executable in executables:
			run([".workspace/" + executable] + executable_args)