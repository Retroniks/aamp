import platform
import subprocess

# Compile code
if platform.system() == "Windows":
	Process = subprocess.Popen(["tools/bam", "target=win64", "config=debug,release", "-s", "unittest/bam.lua"])
else:
	Process = subprocess.Popen(["bam", "target=unix", "config=debug,release", "-s", "unittest/bam.lua"])

Process.wait()

# Run unittester
Process = subprocess.Popen("unittest/unittester_d.exe")
Process.wait()

Process = subprocess.Popen("unittest/unittester.exe")
Process.wait()
