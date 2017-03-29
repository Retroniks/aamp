import platform
import subprocess

def Run(Arguments):
	Process = subprocess.Popen(Arguments)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

# Compile code
if platform.system() == "Windows":
	Run(["tools/bam", "target=win64", "config=debug,release", "-s", "unittest/bam.lua"])
else:
	Run(["bam", "target=unix", "config=debug,release", "compiler=gcc", "-s", "unittest/bam.lua"])
	Run(["bam", "target=unix", "config=debug,release", "compiler=clang", "-s", "unittest/bam.lua"])

# Run unittester
Run(["unittest/workspace/unittester_d", "--no-colors"])
Run(["unittest/workspace/unittester", "--no-colors"])
